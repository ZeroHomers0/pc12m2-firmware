# -*- coding: utf-8 -*-
"""检查内存映射表与 EEPROM 参数描述表的一致性。"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "support"))
import firmware_runner as fw


def main():
    memory = fw.parse_memory_map()
    assert len(memory) >= 275, f"内存映射条目过少: {len(memory)}"

    expected = {
        "system_tick_ready": ("uint8_t", 0x10000006),
        "input_scan_counter": ("uint32_t", 0x10001588),
        "adc_voltage_output": ("uint32_t", 0x10001590),
        "parameter_control_mode": ("uint8_t", 0x1000162C),
        "parameter_voltage_range": ("uint32_t", 0x10001634),
        "parameter_current_range": ("uint32_t", 0x10001630),
        "parameter_start_phase": ("uint32_t", 0x10001658),
        "output_fault_flags": ("uint32_t", 0x1000161C),
        "ui_item_index": ("uint8_t", 0x10001725),
        "auth_pass_flag": ("uint8_t", 0x100020C0),
        "pid_accumulator": ("uint32_t", 0x100020F8),
        "watchdog_timeout_count": ("uint32_t", 0x1000210C),
    }
    for name, (ctype, addr) in expected.items():
        assert name in memory, f"映射缺少 {name}"
        got_kind, got_type, got_addr = memory[name]
        assert (got_kind, got_type, got_addr) == ("value", ctype, addr), (name, memory[name])

    assert memory["output_enable_state"][:2] == ("value", "uint8_t")
    assert memory["output_enable_state_word"] == ("value", "uint32_t", 0x100015CE)
    assert memory["password_part_a"] == ("pointer", "uint8_t", 0x100015E0)
    assert memory["modbus_rx_buffer"] == ("pointer", "uint8_t", 0x10002278)
    assert memory["adc_channel0_samples"] == ("pointer", "uint32_t", 0x10002110)

    header = (fw.FIRMWARE_DIR / "include" / "app" / "parameters.h").read_text(encoding="utf-8")
    register_names = {
        name: int(value, 0)
        for name, value in re.findall(
            r"^\s*(EEPROM_REG_\w+)\s*=\s*(0x[0-9A-Fa-f]+|\d+),?", header, re.M
        )
    }
    text = (fw.FIRMWARE_DIR / "src" / "app" / "parameters.c").read_text(encoding="utf-8")
    start = text.index("eeprom_parameter_table[]")
    end = text.index("};", start)
    table_text = text[start:end]
    entries = []
    for match in re.finditer(
        r"\{\s*&\s*(\w+)\s*,\s*&\s*(\w+)\s*,\s*"
        r"(EEPROM_REG_\w+|0x[0-9A-Fa-f]+|\d+)\s*,\s*"
        r"(PARAMETER_STORAGE_(?:BYTE|WORD))\s*\}",
        table_text,
        re.S,
    ):
        register = match.group(3)
        register_value = register_names[register] if register in register_names else int(register, 0)
        entries.append((match.group(1), match.group(2), register_value, match.group(4)))
    assert len(entries) == 57, f"EEPROM 参数表条目数: {len(entries)}"

    used_registers = {}
    word_count = 0
    for live, shadow, reg, storage in entries:
        width = 32 if storage == "PARAMETER_STORAGE_WORD" else 8
        word_count += width == 32
        for symbol in (live, shadow):
            assert symbol in memory, f"参数表符号不存在: {symbol}"
            kind, ctype, _ = memory[symbol]
            assert kind == "value", f"参数表符号不是值宏: {symbol}"
            expected_type = "uint32_t" if width == 32 else "uint8_t"
            assert ctype == expected_type, f"{symbol} 宽度应为 {expected_type}，实际 {ctype}"
        regs = [reg, reg + 1] if width == 32 else [reg]
        for register in regs:
            assert register not in used_registers, f"EEPROM 寄存器冲突: {register:#x}"
            used_registers[register] = live
    assert word_count == 22, word_count
    print(f"memory map ok: entries={len(memory)} params={len(entries)} regs={len(used_registers)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
