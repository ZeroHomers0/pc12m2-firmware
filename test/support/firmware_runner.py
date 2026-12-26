# -*- coding: utf-8 -*-
"""加载固件构建产物并在 Unicorn 中调用指定函数，供自动化测试使用。"""
import re
import struct
from pathlib import Path

from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_PROT_ALL, UC_HOOK_CODE
from unicorn.arm_const import (
    UC_ARM_REG_R0,
    UC_ARM_REG_R1,
    UC_ARM_REG_R2,
    UC_ARM_REG_R3,
    UC_ARM_REG_SP,
    UC_ARM_REG_LR,
    UC_ARM_REG_PC,
)

ROOT = Path(__file__).resolve().parents[2]
FIRMWARE_DIR = ROOT / "firmware"
ELF_PATH = FIRMWARE_DIR / "build" / "firmware.elf"
BIN_PATH = FIRMWARE_DIR / "build" / "firmware.bin"
MAP_PATH = FIRMWARE_DIR / "build" / "firmware.map"
MEMORY_MAP_HEADER = FIRMWARE_DIR / "include" / "memory" / "firmware_memory_map.h"

RETURN_ADDRESS = 0x3FF00
FLASH_BASE = 0x00000000
FLASH_SIZE = 0x40000
SRAM0_BASE = 0x10000000
SRAM0_SIZE = 0x8000
SRAM1_BASE = 0x2007C000
SRAM1_SIZE = 0x4000
TEST_STACK_POINTER = 0x10007000


def _elf_sections():
    data = ELF_PATH.read_bytes()
    shoff = struct.unpack_from("<I", data, 0x20)[0]
    shentsize = struct.unpack_from("<H", data, 0x2E)[0]
    shnum = struct.unpack_from("<H", data, 0x30)[0]
    shstrndx = struct.unpack_from("<H", data, 0x32)[0]

    def entry(index):
        off = shoff + index * shentsize
        name_off, _, flags, addr, file_off, size = struct.unpack_from(
            "<IIIIII", data, off
        )
        return name_off, flags, addr, file_off, size

    _, _, _, str_off, str_size = entry(shstrndx)
    strings = data[str_off:str_off + str_size]
    sections = {}
    for index in range(shnum):
        name_off, flags, addr, file_off, size = entry(index)
        end = strings.find(b"\0", name_off)
        name = strings[name_off:end].decode("ascii", errors="ignore")
        sections[name] = (addr, file_off, size)
    return sections, data


def load_symbols():
    symbols = {}
    for line in MAP_PATH.read_text(encoding="utf-8").splitlines():
        match = re.match(r"\s+0x([0-9a-fA-F]+)\s+([A-Za-z_]\w*)\s*$", line)
        if match:
            symbols[match.group(2)] = int(match.group(1), 16)
    return symbols


def parse_memory_map():
    """解析 firmware_memory_map.h，返回 name -> (kind, type, address)。"""
    text = MEMORY_MAP_HEADER.read_text(encoding="utf-8")
    result = {}
    value_re = re.compile(
        r"^#define\s+(\w+)\s+\(\*\(volatile\s+(uint(?:8|16|32|64)_t)\s*\*\)\s*(0x[0-9A-Fa-f]+)u\)",
        re.M,
    )
    pointer_re = re.compile(
        r"^#define\s+(\w+)\s+\(\((?:volatile\s+|const\s+)?(uint(?:8|16|32|64)_t)\s*\*\)\s*(0x[0-9A-Fa-f]+)u\)",
        re.M,
    )
    for match in value_re.finditer(text):
        result[match.group(1)] = ("value", match.group(2), int(match.group(3), 16))
    for match in pointer_re.finditer(text):
        result.setdefault(
            match.group(1), ("pointer", match.group(2), int(match.group(3), 16))
        )
    return result


def load_firmware():
    sections, data = _elf_sections()
    uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
    uc.mem_map(FLASH_BASE, FLASH_SIZE, UC_PROT_ALL)
    uc.mem_map(SRAM0_BASE, SRAM0_SIZE, UC_PROT_ALL)
    uc.mem_map(SRAM1_BASE, SRAM1_SIZE, UC_PROT_ALL)
    for base, size in (
        (0x2009C000, 0x1000),  # FIO
        (0x40000000, 0x1000),  # WDT
        (0x40008000, 0x1000),  # TIMER1
        (0x4002C000, 0x1000),  # PINSEL
        (0x40034000, 0x1000),  # ADC0
        (0x40090000, 0x1000),  # TIMER2
        (0x4009C000, 0x1000),  # UART3
        (0x400FC000, 0x1000),  # SCB
        (0xE000E000, 0x1000),  # NVIC
    ):
        uc.mem_map(base, size, UC_PROT_ALL)
    for name in (".isr_vector", ".text", ".fw_image", ".data"):
        if name not in sections:
            continue
        addr, file_off, size = sections[name]
        if size:
            uc.mem_write(addr, data[file_off:file_off + size])
    uc.reg_write(UC_ARM_REG_SP, TEST_STACK_POINTER)
    uc.hook_add(
        UC_HOOK_CODE,
        lambda machine, address, size, user: machine.emu_stop(),
        begin=RETURN_ADDRESS,
        end=RETURN_ADDRESS,
    )
    return uc


def map_page(uc, base, size=0x1000):
    try:
        uc.mem_map(base, size, UC_PROT_ALL)
    except Exception:
        pass


def call(uc, function, args=(), max_insn=5_000_000):
    address = load_symbols()[function] if isinstance(function, str) else function
    registers = (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3)
    for register, value in zip(registers, args):
        uc.reg_write(register, value & 0xFFFFFFFF)
    uc.reg_write(UC_ARM_REG_SP, TEST_STACK_POINTER)
    uc.reg_write(UC_ARM_REG_LR, RETURN_ADDRESS | 1)
    uc.emu_start(address | 1, 0, count=max_insn)
    assert uc.reg_read(UC_ARM_REG_PC) == RETURN_ADDRESS, "function did not return"
    return uc.reg_read(UC_ARM_REG_R0)
