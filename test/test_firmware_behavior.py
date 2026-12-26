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

    print("firmware behavior ok: gpio/input/string/language/pid")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
