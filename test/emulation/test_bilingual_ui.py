# -*- coding: utf-8 -*-
"""PC12M-2 双语菜单：字符串映射、字形覆盖与语言菜单执行级契约。

语言选择作为基本参数菜单第 10 项（索引 9）；原第 9 项手动均流保留。
"""
import os
import re
import sys
from pathlib import Path

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "verification"))

from unicorn import UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_PC, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3

import verify_firmware_equivalence_12 as ver
from verify_firmware_equivalence_12 import machine, run, SYMS

RETURN = 0x3FF00
LANGUAGE_RAM = 0x2007D8A8
MENU_STATE = 0x10001724          # MENU, MENU2
IDLE_TICKS = 0x10001744

KEEP_ORIGINAL = {
    0x4D04, 0x566C, 0x56D8, 0x5F98, 0x5FA0, 0x6BAC,
    0x7488, 0x7490, 0x7D8C, 0x8638, 0x8A64, 0x8A74, 0xA080,
}


def english_entries():
    src = (ROOT / "firmware/src/15_language_strings.c").read_text(encoding="utf-8")
    return [(int(a, 16), t) for a, t in re.findall(r'\{0x([0-9a-fA-F]+),"([^"]*)"\}', src)]


def display_calls():
    out = set()
    for p in (ROOT / "firmware/src").glob("*.c"):
        src = p.read_text(encoding="utf-8", errors="replace")
        for m in re.finditer(r'disp_string\s*\(\s*(?:\(int\))?0x([0-9a-fA-F]+)', src):
            a = int(m.group(1), 16)
            if a >= 0x400:
                out.add(a)
    return out


def c_bytes(expr):
    out = bytearray()
    i = 0
    while i < len(expr):
        if expr[i] == "\\" and i + 1 < len(expr) and expr[i + 1] == "x":
            out.append(int(expr[i + 2:i + 4], 16))
            i += 4
        else:
            out.extend(expr[i].encode("latin1"))
            i += 1
    return bytes(out)


def chinese_overrides():
    src = (ROOT / "firmware/src/strpool.c").read_text(encoding="utf-8")
    blob_src = re.search(r"strpool_override_blob\[\]\s*=\s*(.*?);", src, re.S).group(1)
    blob = b"".join(c_bytes(x) for x in re.findall(r'"((?:[^"\\]|\\.)*)"', blob_src))
    table = re.search(r"strpool_override\[\]\s*=\s*\{(.*?)\};", src, re.S).group(1)
    overrides = {}
    for a, off in re.findall(r"\{\s*0x([0-9a-fA-F]+)\s*,\s*(\d+)\s*\}", table):
        end = blob.index(0, int(off))
        overrides[int(a, 16)] = blob[int(off):end]
    return overrides


def call_strpool(uc, addr, language):
    uc.mem_write(LANGUAGE_RAM, bytes((language, 0, 0, 0)))
    uc.reg_write(UC_ARM_REG_R0, addr)
    uc.reg_write(UC_ARM_REG_LR, RETURN)
    run(uc, SYMS["strpool_map"], max_insn=300000)
    ptr = uc.reg_read(UC_ARM_REG_R0)
    return bytes(uc.mem_read(ptr, 32)).split(b"\0")[0]


def check_strings():
    entries = english_entries()
    assert entries, "English table is empty"
    by_addr = dict(entries)
    original_glyphs = set("0123456789%:. +IVUAWSBP-DCRc,M*FHTEN")
    extended_glyphs = set("OX/GJKLQY")
    for addr, text in entries:
        assert len(text) <= 16, f"English text too wide at 0x{addr:04x}: {len(text)} {text!r}"
        bad = set(text) - original_glyphs - extended_glyphs
        assert not bad, f"English text uses unsupported glyphs at 0x{addr:04x}: {sorted(bad)}"
    missing = sorted(a for a in display_calls() if a not in by_addr and a not in KEEP_ORIGINAL)
    assert not missing, f"visible strings missing translations: {[hex(a) for a in missing]}"
    for addr in (0xffff0001, 0xffff0002, 0xffff0003, 0xffff0004):
        assert addr in by_addr, f"language UI translation missing 0x{addr:08x}"
    expected = {
        0x56C4: "11.AMAX LIM     ", 0x6B78: "9.AMIN LIM      ",
        0x6B8C: "10.PH SFT:      ", 0x6C04: "16.AMAX LIM     ",
        0x78AC: "  REM", 0x78BC: "  PAN", 0x78C8: "  JOG", 0x78D0: " HOLD",
        0x6A80: "SYNC CAL", 0x604C: "9.CUR BAL       ",
        0xffff0001: "10.LANGUAGE     ", 0xffff0002: "SELECT LANGUAGE",
        0xffff0003: "1.CHINESE", 0xffff0004: "2.ENGLISH",
    }
    for addr, text in expected.items():
        assert by_addr[addr] == text, f"translation mismatch 0x{addr:04x}: {by_addr.get(addr)!r}"
    display = (ROOT / "firmware/src/02_lcd_display.c").read_text(encoding="utf-8")
    assert 'ext_char8_map[] = "/GJKLQY"' in display
    for code in ("0xd3ef", "0xd1d4", "0xd4f1", "0xcec4"):
        assert code in display, f"language glyph missing: {code}"
    state = (ROOT / "firmware/src/07_state_machine.c").read_text(encoding="utf-8")
    assert "if (*m2 > 9) *m2 = 9;" in state
    assert "*menu = 0x0d; *m2 = ui_language_get();" in state
    assert "ui_language_save(UI_LANGUAGE_CHINESE);" in state
    assert "firmware_language.h" in (ROOT / "firmware/src/01_startup.c").read_text(encoding="utf-8")
    return entries


def check_execution(entries):
    uc = machine(True)
    for addr, text in entries:
        got = call_strpool(uc, addr, 1)
        assert got == text.encode("ascii"), f"English execution mismatch 0x{addr:04x}: {got!r} != {text!r}"
    overrides = chinese_overrides()
    original = (ROOT / "pc12m2_orig.bin").read_bytes()
    def original_text(addr):
        end = original.index(0, addr)
        return original[addr:end]
    samples = {
        0x5FAC: original_text(0x5FAC),
        0x604C: overrides[0x604C],
        0x6B78: overrides[0x6B78],
        0x56C4: overrides[0x56C4],
        0x6A80: overrides[0x6A80],
        0xffff0001: "10.语言选择     ".encode("gbk"),
        0xffff0002: "选择语言".encode("gbk"),
        0xffff0003: "1.中文".encode("gbk"),
        0xffff0004: b"2.ENGLISH",
    }
    for addr, expected in samples.items():
        got = call_strpool(uc, addr, 0)
        assert got == expected, f"Chinese execution mismatch 0x{addr:04x}: {got!r} != {expected!r}"


def check_english_password_layout():
    uc = machine(True)
    for addr in (0x4cf4, 0x4d20):
        row = bytearray(call_strpool(uc, addr, 1))
        assert len(row) == 16 and row[7:13] == b"------", row
        for col in range(7, 13):
            row[col] = ord("*")
        assert row == b"  PWD: ******   ", row


def check_chinese_menu_pixels():
    # 10. uses columns 0-2, GBK uses columns 3-10, and padding uses 11-15.
    expected = []
    for start, width in ((0, 8), (8, 8), (16, 8), (24, 16), (40, 16),
                         (56, 16), (72, 16), (88, 8), (96, 8), (104, 8),
                         (112, 8), (120, 8)):
        expected.extend([0x40 + pixel % 64 for pixel in range(start, start + width)] * 2)
    for invert in (0, 1):
        uc = machine(True)
        pixels = []
        command = None

        def tap(m, address, size, user):
            nonlocal command
            if address == SYMS["disp_cmd"]:
                command = m.reg_read(UC_ARM_REG_R0) & 0xff
            elif address == SYMS["disp_data"]:
                pixels.append(command)
                assert m.reg_read(UC_ARM_REG_R1) == invert
            m.reg_write(UC_ARM_REG_PC, m.reg_read(UC_ARM_REG_LR))

        for name in ("Delay", "disp_cmd", "disp_data"):
            addr = SYMS[name]
            uc.hook_add(UC_HOOK_CODE, tap, begin=addr, end=addr)
        for reg, value in zip((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3),
                              (0xffff0001, 1, 0, invert)):
            uc.reg_write(reg, value)
        uc.reg_write(UC_ARM_REG_LR, RETURN)
        run(uc, SYMS["disp_string"])
        assert (uc.reg_read(UC_ARM_REG_PC) & ~1) == RETURN
        assert pixels == expected, f"Incorrect pixel columns for Chinese menu item 10, invert={invert}"


def state_machine_call(screen, item, key, language, record_i2c=False, display=None):
    uc = machine(True)
    uc.mem_write(LANGUAGE_RAM, bytes((language, 0, 0, 0)))
    i2c = []
    def skip(m, address, size, user):
        if record_i2c and address == SYMS["i2c_write_reg"]:
            i2c.append((m.reg_read(UC_ARM_REG_R0), m.reg_read(UC_ARM_REG_R1)))
        if display is not None and address == SYMS["disp_string"]:
            display.append(tuple(m.reg_read(reg) for reg in
                                 (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)))
        m.reg_write(UC_ARM_REG_PC, m.reg_read(UC_ARM_REG_LR))
    for name in ("disp_string", "disp_clear", "i2c_write_reg"):
        if name in SYMS:
            a = SYMS[name]
            uc.hook_add(UC_HOOK_CODE, skip, begin=a, end=a + 1)
    uc.mem_write(MENU_STATE, bytes((screen, item, 0, 0)))
    uc.mem_write(IDLE_TICKS, b"\0" * 4)
    uc.reg_write(UC_ARM_REG_R0, key)
    uc.reg_write(UC_ARM_REG_LR, RETURN)
    run(uc, SYMS["state_machine"], max_insn=3_000_000)
    st = uc.mem_read(MENU_STATE, 2)
    return (st[0], st[1], uc.mem_read(LANGUAGE_RAM, 1)[0], i2c)


def check_menu_execution():
    assert state_machine_call(0x0D, 0, 3, 0)[:3] == (0x0D, 1, 0)
    assert state_machine_call(0x0D, 1, 2, 1)[:3] == (0x0D, 0, 1)
    screen, item, lang, i2c = state_machine_call(0x0D, 1, 1, 0, record_i2c=True)
    assert (screen, item, lang) == (2, 9, 1), (screen, item, lang)
    assert i2c and i2c[0] == (1, 0xff), i2c
    screen, item, lang, i2c = state_machine_call(0x0D, 0, 1, 1, record_i2c=True)
    assert (screen, item, lang) == (2, 9, 0), (screen, item, lang)
    assert i2c and i2c[0] == (0, 0xff), i2c
    assert state_machine_call(2, 9, 1, 0)[:3] == (0x0D, 0, 0)
    assert state_machine_call(2, 9, 1, 1)[:3] == (0x0D, 1, 1)


def check_manual_balance_return():
    for language in (0, 1):
        display = []
        assert state_machine_call(0x5a, 0, 4, language, display=display)[:3] == (2, 8, language)
        assert display[-4:] == [(0x604c, 0, 0, 1), (0xffff0001, 1, 0, 0),
                                (0x56d8, 2, 0, 0), (0x56d8, 3, 0, 0)]


def check_english_short_values():
    for name, value in (("disp_number3", 42), ("disp_signed_angle", 98)):
        uc = machine(True)
        uc.mem_write(LANGUAGE_RAM, b"\x01")
        writes = []

        def capture(m, address, size, user):
            writes.append((m.reg_read(UC_ARM_REG_R0), m.reg_read(UC_ARM_REG_R2)))
            m.reg_write(UC_ARM_REG_PC, m.reg_read(UC_ARM_REG_LR))

        addr = SYMS["disp_render_char8"]
        uc.hook_add(UC_HOOK_CODE, capture, begin=addr, end=addr)
        for reg, val in zip((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3),
                            (value, 0, 11, 1)):
            uc.reg_write(reg, val)
        uc.reg_write(UC_ARM_REG_LR, RETURN)
        run(uc, SYMS[name])
        assert [col for _, col in writes] == [11, 12, 13, 14]
        assert writes[-1] == (0x20, 14)


def main():
    entries = check_strings()
    check_execution(entries)
    check_english_password_layout()
    check_chinese_menu_pixels()
    check_menu_execution()
    check_manual_balance_return()
    check_english_short_values()
    print(f"BILINGUAL_UI_12: PASS translations={len(entries)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
