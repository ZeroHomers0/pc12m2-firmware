# -*- coding: utf-8 -*-
"""执行 Modbus RTU 帧处理，校验读写响应、异常响应与帧门控行为。"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "support"))
import firmware_runner as fw

from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0


def crc16(data):
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc & 0xFFFF


def frame(body):
    value = crc16(body)
    return bytes(body) + struct.pack("<H", value)


def expect_exception(function_code, exception_code, slave=1):
    body = bytes([slave, function_code, exception_code])
    return body + struct.pack("<H", crc16(body))


def lookup_memory():
    memory = fw.parse_memory_map()
    return {name: info[2] for name, info in memory.items()}


def run_frame(payload, setup=None, slave_address=1, frame_state=5, configured_slave=1):
    uc = fw.load_firmware()
    addresses = lookup_memory()
    symbols = fw.load_symbols()
    rx_address = addresses["modbus_rx_buffer"]
    tx_address = addresses["modbus_tx_buffer"]

    for offset, byte in enumerate(payload):
        uc.mem_write(rx_address + offset, bytes([byte]))
    uc.mem_write(addresses["comm_tx_len"], bytes([len(payload)]))
    uc.mem_write(addresses["comm_state"], bytes([frame_state]))
    uc.mem_write(addresses["parameter_slave_address"], bytes([configured_slave]))

    if setup is not None:
        setup(uc, addresses)

    sent = []
    sync_calls = []
    tx_function = symbols["uart3_tx_byte"]
    sync_function = symbols["parameters_sync_to_eeprom"]

    def hook_tx(machine, address, size, user):
        count = machine.reg_read(UC_ARM_REG_R0) & 0xFF
        sent.append(bytes(machine.mem_read(tx_address, count)))
        machine.reg_write(UC_ARM_REG_PC, machine.reg_read(UC_ARM_REG_LR))

    def hook_sync(machine, address, size, user):
        sync_calls.append(1)
        machine.reg_write(UC_ARM_REG_PC, machine.reg_read(UC_ARM_REG_LR))

    hooks = [
        uc.hook_add(UC_HOOK_CODE, hook_tx, begin=tx_function, end=tx_function),
        uc.hook_add(UC_HOOK_CODE, hook_sync, begin=sync_function, end=sync_function),
    ]
    try:
        fw.call(uc, "modbus_process_frame", (), max_insn=2_000_000)
    finally:
        for hook in reversed(hooks):
            uc.hook_del(hook)
    return uc, sent, sync_calls, addresses


def pack_u32(value):
    return struct.pack("<I", value)


def main():
    # 0x03 读字节型寄存器：控制方式（协议寄存器 0x01）。
    def setup_read_byte(uc, addresses):
        uc.mem_write(addresses["parameter_control_mode"], bytes([2]))

    uc, sent, sync_calls, _ = run_frame(
        frame(bytes([0x01, 0x03, 0x10, 0x01, 0x00, 0x01])), setup=setup_read_byte
    )
    assert sync_calls == []
    expected_body = bytes([0x01, 0x03, 0x02, 0x00, 0x02])
    assert sent == [expected_body + struct.pack("<H", crc16(expected_body))]

    # 0x03 读双字节寄存器：电流量程（协议寄存器 0x03）。
    def setup_read_word(uc, addresses):
        uc.mem_write(addresses["parameter_current_range"], pack_u32(0x2468))

    uc, sent, _, _ = run_frame(
        frame(bytes([0x01, 0x03, 0x10, 0x03, 0x00, 0x01])), setup=setup_read_word
    )
    expected_body = bytes([0x01, 0x03, 0x02, 0x24, 0x68])
    assert sent == [expected_body + struct.pack("<H", crc16(expected_body))]

    # CRC 校验失败：从站设备故障异常。
    bad = bytearray(frame(bytes([0x01, 0x03, 0x10, 0x01, 0x00, 0x01])))
    bad[-1] ^= 0xFF
    uc, sent, _, _ = run_frame(bytes(bad))
    assert sent == [expect_exception(0x83, 0x04)]

    # 不支持的功能码：非法功能异常。
    uc, sent, _, _ = run_frame(frame(bytes([0x01, 0x04, 0x10, 0x01, 0x00, 0x01])))
    assert sent == [expect_exception(0x84, 0x01)]

    # 0x06 写单寄存器：写入电压量程并同步参数。
    def setup_write_single(uc, addresses):
        uc.mem_write(addresses["parameter_voltage_range"], pack_u32(100))

    uc, sent, sync_calls, addresses = run_frame(
        frame(bytes([0x01, 0x06, 0x10, 0x02, 0x00, 0x64])), setup=setup_write_single
    )
    assert sync_calls == [1]
    assert struct.unpack("<I", uc.mem_read(addresses["parameter_voltage_range"], 4))[0] == 100
    expected_body = bytes([0x01, 0x06, 0x10, 0x02, 0x00, 0x64])
    assert sent == [expected_body + struct.pack("<H", crc16(expected_body))]

    # 0x06 写入越界：非法数据值，且不改变参数。
    def setup_write_single_invalid(uc, addresses):
        uc.mem_write(addresses["parameter_voltage_range"], pack_u32(100))

    uc, sent, sync_calls, addresses = run_frame(
        frame(bytes([0x01, 0x06, 0x10, 0x02, 0x00, 0x09])), setup=setup_write_single_invalid
    )
    assert sync_calls == []
    assert struct.unpack("<I", uc.mem_read(addresses["parameter_voltage_range"], 4))[0] == 100
    assert sent == [expect_exception(0x86, 0x03)]

    # 0x06 写不存在的单写寄存器：非法地址。
    uc, sent, sync_calls, _ = run_frame(frame(bytes([0x01, 0x06, 0x10, 0x3F, 0x00, 0x01])))
    assert sync_calls == []
    assert sent == [expect_exception(0x86, 0x02)]

    # 0x06 地址高字节错误：非法地址。
    uc, sent, sync_calls, _ = run_frame(frame(bytes([0x01, 0x06, 0x11, 0x02, 0x00, 0x64])))
    assert sync_calls == []
    assert sent == [expect_exception(0x86, 0x02)]

    # 0x10 写多个寄存器：从协议寄存器 0x02 起连续写两个量程。
    def setup_write_multi(uc, addresses):
        uc.mem_write(addresses["parameter_voltage_range"], pack_u32(0))
        uc.mem_write(addresses["parameter_current_range"], pack_u32(0))

    payload = bytes([0x01, 0x10, 0x10, 0x02, 0x00, 0x02, 0x04, 0x00, 0x64, 0x01, 0x2C])
    uc, sent, sync_calls, addresses = run_frame(frame(payload), setup=setup_write_multi)
    assert sync_calls == []
    assert struct.unpack("<I", uc.mem_read(addresses["parameter_voltage_range"], 4))[0] == 100
    assert struct.unpack("<I", uc.mem_read(addresses["parameter_current_range"], 4))[0] == 300
    expected_body = bytes([0x01, 0x10, 0x10, 0x02, 0x00, 0x02])
    assert sent == [expected_body + struct.pack("<H", crc16(expected_body))]

    # 0x10 数量为 0：非法数据值。
    uc, sent, _, _ = run_frame(frame(bytes([0x01, 0x10, 0x10, 0x02, 0x00, 0x00])))
    assert sent == [expect_exception(0x90, 0x03)]

    # 0x10 字节数与数量不一致：非法数据值。
    uc, sent, _, _ = run_frame(
        frame(bytes([0x01, 0x10, 0x10, 0x02, 0x00, 0x02, 0x02, 0x00, 0x64]))
    )
    assert sent == [expect_exception(0x90, 0x03)]

    # 从站地址不匹配：不发送响应，帧状态复位。
    payload = frame(bytes([0x01, 0x03, 0x10, 0x01, 0x00, 0x01]))
    uc, sent, _, addresses = run_frame(payload, configured_slave=2)
    assert sent == []
    assert uc.mem_read(addresses["comm_state"], 1)[0] == 0

    # 帧状态未就绪：直接忽略。
    uc, sent, sync_calls, _ = run_frame(
        frame(bytes([0x01, 0x03, 0x10, 0x01, 0x00, 0x01])), frame_state=0
    )
    assert sent == []
    assert sync_calls == []

    print("modbus behavior ok: read/write/multi/exception/gate")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
