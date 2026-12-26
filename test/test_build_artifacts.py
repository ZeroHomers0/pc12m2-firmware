# -*- coding: utf-8 -*-
"""检查固件构建产物、向量表、CRP 配置与关键符号。"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "support"))
import firmware_runner as fw


def main():
    for path in (fw.ELF_PATH, fw.BIN_PATH, fw.MAP_PATH, fw.FIRMWARE_DIR / "build" / "firmware.hex"):
        assert path.exists(), f"缺少构建产物: {path}"

    image = fw.BIN_PATH.read_bytes()
    assert 0x300 < len(image) <= 0x40000, f"固件大小异常: {len(image)}"
    stack_pointer = struct.unpack_from("<I", image, 0)[0]
    reset_vector = struct.unpack_from("<I", image, 4)[0]
    assert stack_pointer == 0x100029A0, f"初始栈顶异常: {stack_pointer:#x}"
    assert reset_vector & 1 and 0x300 <= (reset_vector & ~1) < len(image)
    assert struct.unpack_from("<I", image, 0x2FC)[0] == 0xFFFFFFFF, "CRP 字必须为 0xFFFFFFFF"

    symbols = fw.load_symbols()
    required = (
        "main",
        "SystemInit",
        "ui_state_machine_process",
        "output_stage",
        "modbus_process_frame",
        "crc16_compute",
        "bsp_gpio_p0_22_set",
        "input_check_interlock",
        "display_draw_string",
        "ui_string_resolve",
        "closed_loop_compute_pid",
        "adc0_scan_channels",
        "uart3_init",
        "parameters_load_config",
        "parameters_sync_to_eeprom",
        "auth_verify_loop",
    )
    missing = [name for name in required if name not in symbols]
    assert not missing, f"ELF 缺少符号: {missing}"

    sections, _ = fw._elf_sections()
    assert sections[".text"][0] >= 0x300
    assert sections[".fw_image"][0] == 0x10000000
    print(f"build artifacts ok: size={len(image)} symbols={len(symbols)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
