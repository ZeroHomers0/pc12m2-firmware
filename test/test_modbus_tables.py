# -*- coding: utf-8 -*-
"""检查 Modbus 协议常量、寄存器地址枚举与读写分派的一致性。"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "support"))
import firmware_runner as fw


def parse_register_addresses(text):
    addresses = {}
    for name, value in re.findall(r"(MODBUS_REG_\w+)\s*=\s*0x([0-9A-Fa-f]+)", text):
        address = int(value, 16)
        assert name not in addresses, f"重复的寄存器名称: {name}"
        addresses[name] = address
    values = list(addresses.values())
    assert len(set(values)) == len(values), "寄存器枚举地址重复"
    assert set(values) == set(range(1, 0x40)), f"寄存器枚举未完整覆盖 0x01-0x3F: {len(values)}"
    return addresses


def parse_named_constants(text, prefix):
    constants = {}
    for name, value in re.findall(rf"({prefix}\w*)\s*=\s*0x([0-9A-Fa-f]+)", text):
        assert name not in constants, f"重复常量名称: {name}"
        constants[name] = int(value, 16)
    return constants


def parse_cases(text, function_name, addresses, register_index_offset=0):
    def resolve(label):
        if label.startswith("MODBUS_REG_"):
            name = label.split()[0]
            assert name in addresses, f"未定义寄存器: {name}"
            return addresses[name] + register_index_offset
        return int(label, 0)

    start = text.index(function_name)
    switch = text.index("switch", start)
    end = text.index("\n  }", switch)
    body = text[switch:end]
    cases = {}
    pending = []
    label_re = re.compile(r"case\s+(MODBUS_REG_\w+|0x[0-9A-Fa-f]+|\d+)(?:\s*-\s*1)?\s*:")
    for line in body.splitlines():
        labels = label_re.findall(line)
        if labels:
            pending.extend(resolve(label) for label in labels)
            rest = line.split(":", 1)[1].strip()
            if not rest:
                continue
            stmt = rest
        else:
            stmt = line.strip()
        if not pending or not stmt or stmt.startswith("switch") or stmt.startswith("{"):
            continue
        if stmt.startswith("break") or stmt.startswith("default"):
            pending = []
            continue
        for label in set(pending):
            assert label not in cases, f"重复 case: {label:#x}"
            cases[label] = stmt
        pending = []
    return cases


def main():
    header_text = (fw.FIRMWARE_DIR / "include" / "protocol" / "modbus.h").read_text(
        encoding="utf-8"
    )
    registers_text = (fw.FIRMWARE_DIR / "src" / "protocol" / "modbus_registers.c").read_text(
        encoding="utf-8"
    )
    server_text = (fw.FIRMWARE_DIR / "src" / "protocol" / "modbus_server.c").read_text(
        encoding="utf-8"
    )
    single_write_text = (
        fw.FIRMWARE_DIR / "src" / "protocol" / "modbus_write_single.c"
    ).read_text(encoding="utf-8")
    protocol_text = server_text + "\n" + single_write_text

    addresses = parse_register_addresses(header_text)
    functions = parse_named_constants(header_text, "MODBUS_FUNCTION_")
    exceptions = parse_named_constants(header_text, "MODBUS_EXCEPTION_")
    address_high = parse_named_constants(header_text, "MODBUS_REGISTER_ADDRESS_HIGH_BYTE")

    assert functions == {
        "MODBUS_FUNCTION_READ_HOLDING_REGISTERS": 0x03,
        "MODBUS_FUNCTION_WRITE_SINGLE_REGISTER": 0x06,
        "MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS": 0x10,
        "MODBUS_FUNCTION_EXCEPTION_FLAG": 0x80,
        "MODBUS_FUNCTION_READ_HOLDING_REGISTERS_EXCEPTION": 0x83,
        "MODBUS_FUNCTION_WRITE_SINGLE_REGISTER_EXCEPTION": 0x86,
        "MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS_EXCEPTION": 0x90,
    }
    for request_name, response_name in (
        (
            "MODBUS_FUNCTION_READ_HOLDING_REGISTERS",
            "MODBUS_FUNCTION_READ_HOLDING_REGISTERS_EXCEPTION",
        ),
        (
            "MODBUS_FUNCTION_WRITE_SINGLE_REGISTER",
            "MODBUS_FUNCTION_WRITE_SINGLE_REGISTER_EXCEPTION",
        ),
        (
            "MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS",
            "MODBUS_FUNCTION_WRITE_MULTIPLE_REGISTERS_EXCEPTION",
        ),
    ):
        assert functions[response_name] == functions[request_name] | 0x80
    assert exceptions == {
        "MODBUS_EXCEPTION_ILLEGAL_FUNCTION": 0x01,
        "MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS": 0x02,
        "MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE": 0x03,
        "MODBUS_EXCEPTION_SLAVE_DEVICE_FAILURE": 0x04,
    }
    assert address_high == {"MODBUS_REGISTER_ADDRESS_HIGH_BYTE": 0x10}
    assert addresses["MODBUS_REG_VOLTAGE_CALIBRATION"] == 0x37
    assert addresses["MODBUS_REG_EMERGENCY_STOP"] == 0x38
    assert addresses["MODBUS_REG_OUTPUT_DIVISOR"] == 0x3F

    # 分派表的 case 使用协议地址减 1 作为下标。
    read_cases = parse_cases(registers_text, "modbus_read_register(", addresses, -1)
    write_cases = parse_cases(registers_text, "modbus_write_registers(", addresses, -1)
    assert set(read_cases) == set(range(0x00, 0x3F)), f"read 表范围异常: {len(read_cases)}"
    assert set(write_cases) == set(range(0x00, 0x3E)), f"write 表范围异常: {len(write_cases)}"
    assert "MODBUS_READ_REGISTER_COUNT" in registers_text
    assert "MODBUS_WRITE_REGISTER_COUNT" in registers_text

    server_cases = parse_cases(single_write_text, "modbus_execute_single_write(", addresses)
    assert len(server_cases) == 53, f"单写 case 数量: {len(server_cases)}"
    for text, label in (
        (registers_text, "寄存器分派"),
        (server_text, "服务端"),
        (single_write_text, "单写处理"),
    ):
        assert not re.search(r"case\s+0x", text), f"{label}仍含裸十六进制 case"

    memory = fw.parse_memory_map()
    checks = {
        0x00: "parameter_control_mode",
        0x01: "parameter_voltage_range",
        0x02: "parameter_current_range",
        0x08: "parameter_phase_limit",
        0x14: "parameter_phase_loss_enable",
        0x16: "parameter_pid_profile",
        0x17: "pid_active_kp",
        0x18: "pid_active_ki",
        0x1A: None,
        0x1F: None,
        0x24: None,
        0x25: None,
        0x27: "adc_reference_output",
        0x2E: "parameter_slave_address",
        0x3E: "output_divisor",
    }
    for reg, symbol in checks.items():
        stmt = read_cases[reg]
        if symbol is None:
            assert "= 0" in stmt, f"read reg {reg:#x} 应为零值: {stmt!r}"
        else:
            assert symbol in stmt, f"read reg {reg:#x} 应使用 {symbol}: {stmt!r}"
            assert symbol in memory

    write_checks = {
        0x00: "parameter_control_mode",
        0x17: "parameter_profile4_gain_a",
        0x18: "parameter_profile4_gain_b",
        0x1A: "modbus_scratch",
        0x24: "modbus_scratch",
        0x27: "adc_reference_output",
        0x2E: "parameter_slave_address",
        0x3D: "parameter_start_phase",
    }
    for reg, symbol in write_checks.items():
        stmt = write_cases[reg]
        assert symbol in stmt, f"write reg {reg:#x} 应使用 {symbol}: {stmt!r}"
        assert symbol in memory

    # 协议处理路径使用具名功能码、异常码、寄存器地址与高字节。
    assert "MODBUS_FUNCTION_EXCEPTION_FLAG" in protocol_text
    assert "MODBUS_REGISTER_ADDRESS_HIGH_BYTE" in protocol_text
    for name in list(functions) + list(exceptions):
        assert name in protocol_text, f"Modbus 处理文件未使用具名协议常量: {name}"
    assert "MODBUS_REG_START_PHASE" in protocol_text
    assert "MODBUS_REG_OUTPUT_DIVISOR" in protocol_text
    assert "MODBUS_WRITE_REGISTER_COUNT" in protocol_text
    assert "MODBUS_READ_REGISTER_COUNT" in protocol_text
    assert "frame[1] + 0x80" not in protocol_text
    assert "modbus_execute_single_write" in server_text

    print(
        f"modbus tables ok: regs={len(addresses)} read={len(read_cases)} "
        f"write={len(write_cases)} single={len(server_cases)}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
