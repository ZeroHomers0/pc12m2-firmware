# -*- coding: utf-8 -*-
"""检查显示字符串资源、英文翻译与中文 GBK 字符串池的一致性。"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "support"))
import firmware_runner as fw


def parse_ui_strings():
    text = (fw.FIRMWARE_DIR / "include" / "app" / "ui_strings.h").read_text(encoding="utf-8")
    return [
        (name, int(addr, 16))
        for name, addr in re.findall(r"#define\s+(UI_STR_[A-Z0-9_]+)\s+0x([0-9A-Fa-f]+)u", text)
    ]


def parse_english_table():
    text = (fw.FIRMWARE_DIR / "src" / "app" / "language_strings_en.c").read_text(encoding="utf-8")
    return [
        (int(addr, 16), text_value)
        for addr, text_value in re.findall(r"\{\s*0x([0-9A-Fa-f]+)\s*,\s*\"([^\"]*)\"\s*\}", text)
    ]


def main():
    entries = parse_ui_strings()
    assert len(entries) == 156, len(entries)
    names = [name for name, _ in entries]
    assert len(names) == len(set(names)), "UI_STR 宏名重复"
    addresses = {addr for _, addr in entries}
    assert len(addresses) == len(entries), "UI_STR 地址重复"

    english = parse_english_table()
    assert len(english) == 149, len(english)
    english_map = dict(english)
    assert len(english_map) == len(english), "英文表地址重复"

    # 英文表省略纯空格/单位/符号/标点行（由原 ASCII 资源或空白补齐）。
    allowed_missing = {
        "UI_STR_MAIN_CALIBRATION_VALUE",
        "UI_STR_CALIBRATION_RESULT_SHARED",
        "UI_STR_CALIBRATION_RESULT_VALUE_4",
        "UI_STR_BASIC_SHARED_LABEL",
        "UI_STR_BASIC_SHARED_LABEL_ALT",
        "UI_STR_BASIC_EDIT_LABEL_13",
        "UI_STR_UNIT_VOLT",
        "UI_STR_UNIT_AMPERE",
        "UI_STR_PROTECTION_SHARED_LABEL",
        "UI_STR_UNIT_DEGREE",
        "UI_STR_PARITY_STOP",
        "UI_STR_RUNTIME_HOURS_SHARED",
    }
    missing = {name for name, addr in entries if addr not in english_map}
    assert missing == allowed_missing, f"英文翻译覆盖差异: {sorted(missing ^ allowed_missing)}"

    allowed_glyphs = set(" %-.0123456789:ABCDEFGHIJKLMNOPQRSTUVWXYc")
    for addr, text_value in english:
        assert len(text_value) <= 16, f"英文文本超过 16 列: {addr:#x} {text_value!r}"
        bad = set(text_value) - allowed_glyphs
        assert not bad, f"英文文本含不支持的字符: {addr:#x} {bad}"

    for addr, expected_text in {
        0x42C8: "INPUT:        % ",
        0x4334: "FAULT ",
        0x4340: "STOP  ",
        0x4348: "RUN   ",
        0x56C4: "11.AMAX LIM     ",
        0x6ACC: "MODEL:PC12M-2   ",
    }.items():
        assert english_map.get(addr) == expected_text, (hex(addr), english_map.get(addr))

    uc = fw.load_firmware()
    overrides = {
        0x56C4: "11αmax限制:   度",
        0x6A80: "同步校准",
        0x6ACC: "型号:PC12M-2",
        0x6AD8: "版本:V2.0",
        0x6AE8: "厂商:XIANPOWER",
        0x6AF8: "电话:02984205750",
        0x604C: "9.手动均流      ",
    }
    for addr, expected_text in overrides.items():
        pointer = fw.call(uc, "ui_string_resolve", (addr,))
        text_value = bytes(uc.mem_read(pointer, 64)).split(b"\0")[0].decode("gbk")
        assert text_value == expected_text, (hex(addr), text_value, expected_text)

    # 语言菜单项与页面标题统一为“显示语言设置”。
    for addr, expected_text in {
        0xFFFF0001: "10.显示语言设置 ",
        0xFFFF0002: "显示语言设置",
        0xFFFF0003: "1.中文",
        0xFFFF0004: "2.ENGLISH",
    }.items():
        pointer = fw.call(uc, "ui_string_resolve", (addr,))
        text_value = bytes(uc.mem_read(pointer, 64)).split(b"\0")[0].decode("gbk")
        assert text_value == expected_text, (hex(addr), text_value, expected_text)

    # 英文界面保持原有菜单与标题文案。
    fw.call(uc, "ui_language_save", (1,))
    for addr, expected_text in {
        0xFFFF0001: "10.LANGUAGE     ",
        0xFFFF0002: "SELECT LANGUAGE",
    }.items():
        pointer = fw.call(uc, "ui_string_resolve", (addr,))
        text_value = bytes(uc.mem_read(pointer, 64)).split(b"\0")[0].decode("ascii")
        assert text_value == expected_text, (hex(addr), text_value, expected_text)

    lcd = (fw.FIRMWARE_DIR / "src" / "drivers" / "lcd_resources.c").read_text(encoding="utf-8")
    assert 'ext_char8_map[] = "/GJKLQY"' in lcd
    for code in ("0xcfd4", "0xcabe", "0xd3ef", "0xd1d4", "0xd4f1", "0xcec4"):
        assert code in lcd, f"缺少语言设置页字形: {code}"
    # “设”“置”位于内置 GBK 字形映射表中。
    image = (fw.FIRMWARE_DIR / "assets" / "sram_init_image.bin").read_bytes()
    map_offset = 0x11E8
    builtin_codes = {
        (image[map_offset + i * 2] << 8) | image[map_offset + i * 2 + 1]
        for i in range(0x8F)
    }
    assert {0xC9E8, 0xD6C3} <= builtin_codes, "内置字库缺少“设”或“置”"
    print(f"display resources ok: ui_str={len(entries)} english={len(english)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
