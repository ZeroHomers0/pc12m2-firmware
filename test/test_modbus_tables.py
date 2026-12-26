# -*- coding: utf-8 -*-
"""检查 Modbus 读写寄存器分派表与内存映射一致性。"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "support"))
import firmware_runner as fw


def parse_cases(text, function_name):
    start = text.index(function_name)
    switch = text.index("switch", start)
    end = text.index("\n  }", switch)
    body = text[switch:end]
    cases = {}
    pending = []
    for line in body.splitlines():
        labels = re.findall(r"case\s+(0x[0-9A-Fa-f]+|\d+)\s*:", line)
        if labels:
            pending.extend(int(label, 0) for label in labels)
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
        for label in pending:
            cases[label] = stmt
        pending = []
    return cases


def main():
    text = (fw.FIRMWARE_DIR / "src" / "protocol" / "modbus_registers.c").read_text(encoding="utf-8")
    read_cases = parse_cases(text, "modbus_read_register(")
    write_cases = parse_cases(text, "modbus_write_registers(")
    assert set(read_cases) == set(range(0x00, 0x3F)), f"read 表范围异常: {len(read_cases)}"
    assert set(write_cases) == set(range(0x00, 0x3E)), f"write 表范围异常: {len(write_cases)}"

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
    print(f"modbus tables ok: read={len(read_cases)} write={len(write_cases)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
