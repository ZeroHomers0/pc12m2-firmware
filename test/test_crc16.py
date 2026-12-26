# -*- coding: utf-8 -*-
"""验证 CRC16 查表数据与固件 CRC16 计算函数。"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "support"))
import firmware_runner as fw


def modbus_crc16(data):
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
    return crc


def parse_tables():
    text = (fw.FIRMWARE_DIR / "generated" / "crc16_tables.c").read_text(encoding="utf-8")
    tables = {}
    for name in ("crc16_low_result_table", "crc16_high_result_table"):
        match = re.search(rf"{name}\[256\]\s*=\s*\{{(.*?)\}};", text, re.S)
        assert match, f"缺少表 {name}"
        values = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{2})", match.group(1))]
        assert len(values) == 256
        tables[name] = values
    return tables


def main():
    tables = parse_tables()
    expected_low = []
    expected_high = []
    for value in range(256):
        crc = value
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
        expected_low.append(crc & 0xFF)
        expected_high.append(crc >> 8)
    assert tables["crc16_low_result_table"] == expected_low
    assert tables["crc16_high_result_table"] == expected_high

    uc = fw.load_firmware()
    vectors = [
        b"",
        b"\x00",
        b"\x01\x03\x00\x00\x00\x0A",
        b"\x01\x06\x00\x01\x00\x0A",
        bytes(range(32)),
        bytes((index * 73 + 19) & 0xFF for index in range(255)),
    ]
    for payload in vectors:
        uc.mem_write(0x10003000, payload or b"\x00")
        result = fw.call(uc, "crc16_compute", (0x10003000, len(payload))) & 0xFFFF
        expected = modbus_crc16(payload)
        assert result == expected, f"CRC mismatch len={len(payload)}: {result:#x} != {expected:#x}"
    print(f"crc16 ok: tables=256x2 vectors={len(vectors)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
