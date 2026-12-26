# -*- coding: utf-8 -*-
"""通过 Unicorn 执行验证若干固件函数的基本行为。"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "support"))
import firmware_runner as fw

FIO_BASE = 0x2009C000
FIO0_PIN = FIO_BASE + 0x14
FIO0_SET = FIO_BASE + 0x18
FIO0_CLR = FIO_BASE + 0x1C


def main():
    # GPIO 输出：置位/清零分别写 SET/CLR 寄存器对应位。
    uc = fw.load_firmware()
    fw.call(uc, "bsp_gpio_p0_22_set", (1,))
    assert struct.unpack("<I", uc.mem_read(FIO0_SET, 4))[0] == 0x00400000
    uc = fw.load_firmware()
    fw.call(uc, "bsp_gpio_p0_22_set", (0,))
    assert struct.unpack("<I", uc.mem_read(FIO0_CLR, 4))[0] == 0x00400000

    # 输入联锁：P0.2 与 P0.3 同时为低时返回 1。
    for pin_value, expected in ((0, 1), (0x4, 0), (0x8, 0), (0xC, 0)):
        uc = fw.load_firmware()
        uc.mem_write(FIO0_PIN, struct.pack("<I", pin_value))
        result = fw.call(uc, "input_check_interlock") & 0xFFFFFFFF
        assert result == expected, f"interlock pin={pin_value:#x}: {result} != {expected}"

    # 显示字符串解析：中文默认返回 GBK 文本指针；定制文案与未知地址原样返回。
    uc = fw.load_firmware()
    pointer = fw.call(uc, "ui_string_resolve", (0x4334,))
    text = bytes(uc.mem_read(pointer, 16)).split(b"\0")[0].decode("gbk")
    assert text == "故障", text
    pointer = fw.call(uc, "ui_string_resolve", (0x6ACC,))
    text = bytes(uc.mem_read(pointer, 32)).split(b"\0")[0].decode("gbk")
    assert text == "型号:PC12M-2", text
    result = fw.call(uc, "ui_string_resolve", (0x100015CC,)) & 0xFFFFFFFF
    assert result == 0x100015CC

    # 切换英文后按显示地址返回英文文本。
    fw.call(uc, "ui_language_save", (1,))
    pointer = fw.call(uc, "ui_string_resolve", (0x42C8,))
    text = bytes(uc.mem_read(pointer, 20)).split(b"\0")[0].decode("ascii")
    assert text == "INPUT:        % ", text

    # PID 节流包装：计数回绕时直接返回缓存结果。
    memory = fw.parse_memory_map()
    addr_counter = memory["pid_recalculate_counter"][2]
    addr_cached = memory["pid_cached_output"][2]
    addr_mode = memory["parameter_control_mode"][2]
    addr_voltage_range = memory["parameter_voltage_range"][2]
    addr_current_range = memory["parameter_current_range"][2]
    addr_accumulator = memory["pid_accumulator"][2]
    uc = fw.load_firmware()
    uc.mem_write(addr_counter, struct.pack("<I", 0xFFFFFFFF))
    uc.mem_write(addr_cached, struct.pack("<I", 0x12345678))
    result = fw.call(uc, "closed_loop_compute_throttled", (1000, 500, 5, 3)) & 0xFFFFFFFF
    assert result == 0x12345678
    assert struct.unpack("<I", uc.mem_read(addr_counter, 4))[0] == 0

    # 正常重算时累加器被钳位在上下限之间。
    uc = fw.load_firmware()
    uc.mem_write(addr_counter, struct.pack("<I", 0))
    uc.mem_write(addr_mode, b"\x00")
    uc.mem_write(addr_voltage_range, struct.pack("<I", 5000))
    uc.mem_write(addr_current_range, struct.pack("<I", 5000))
    uc.mem_write(addr_accumulator, struct.pack("<I", 0))
    result = fw.call(uc, "closed_loop_compute_throttled", (3000, 1000, 5, 3)) & 0xFFFFFFFF
    assert result == struct.unpack("<I", uc.mem_read(addr_accumulator, 4))[0]
    assert 0x5CC60 <= result <= 0x116520

    # PID 分段除数表：覆盖各量程边界，超表尾范围保持原值。
    boundary_cases = [
        (0, 8), (219, 8), (220, 15), (549, 15), (550, 30), (999, 30),
        (1000, 42), (1499, 42), (1500, 55), (1999, 55), (2000, 80),
        (2499, 80), (2500, 100), (2999, 100), (3000, 120), (3999, 120),
        (4000, 150), (4999, 150), (5000, 180), (6000, 180),
    ]
    addr_divisor = memory["pid_divisor"][2]
    addr_pid_active = memory["pid_active"][2]
    for mode, range_symbol, expected_cases in (
        (0, "parameter_voltage_range", boundary_cases),
        (1, "parameter_current_range", boundary_cases),
    ):
        addr_range = memory[range_symbol][2]
        for range_value, expected_divisor in expected_cases:
            uc = fw.load_firmware()
            uc.mem_write(addr_mode, bytes([mode]))
            uc.mem_write(addr_pid_active, struct.pack("<I", 0))
            uc.mem_write(addr_range, struct.pack("<I", range_value))
            uc.mem_write(addr_divisor, struct.pack("<I", 0))
            fw.call(uc, "closed_loop_compute_pid", (0, 0, 0, 0))
            got = struct.unpack("<I", uc.mem_read(addr_divisor, 4))[0]
            assert got == expected_divisor, (mode, range_value, got, expected_divisor)

    # 模式 2 使用固定除数；超表尾区间保持调用前除数。
    for mode, pre_divisor, expected_divisor in ((2, 0, 70), (0, 99, 99)):
        uc = fw.load_firmware()
        uc.mem_write(addr_mode, bytes([mode]))
        uc.mem_write(addr_pid_active, struct.pack("<I", 0))
        uc.mem_write(addr_voltage_range, struct.pack("<I", 6001))
        uc.mem_write(addr_divisor, struct.pack("<I", pre_divisor))
        fw.call(uc, "closed_loop_compute_pid", (0, 0, 0, 0))
        got = struct.unpack("<I", uc.mem_read(addr_divisor, 4))[0]
        assert got == expected_divisor, (mode, got, expected_divisor)

    print("firmware behavior ok: gpio/input/string/language/pid/pid-range-table")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
