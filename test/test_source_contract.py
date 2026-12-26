# -*- coding: utf-8 -*-
"""检查源码目录结构、格式和术语约束。"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware"

FORBIDDEN_TERMS = re.compile(
    "LPC1765" "FBD100|LPC1765" r"\.bin|"
    "\u9006\u5411|\u53cd\u7f16\u8bd1|\u53cd\u6c47\u7f16|Ghi" "dra|"
    "\u539f ?BIN|\u539fBIN|\u539f\u56fa\u4ef6|\u539f\u673a|\u539f\u5382|"
    "\u8bc1\u636e|\u72b6\u6001\u69fd|A" "/B|\u7b49\u4ef7\u5b9e\u73b0|\u6e90\u7801\u5bfc\u51fa"
)
TEXT_SUFFIXES = {".c", ".h", ".s", ".ld", ".py", ".md", ".txt", ".sh", ".ps1", ".yml"}


def main():
    issues = []
    for path in sorted(ROOT.rglob("*")):
        if not path.is_file() or ".git" in path.parts:
            continue
        if any(part in {"build", "release", "backup", "tmp", "__pycache__"} for part in path.parts):
            continue
        if path.parts[0] in {"hardware"}:
            continue
        if path.name == "test_source_contract.py":
            continue
        if path.suffix.lower() not in TEXT_SUFFIXES and path.name not in {".gitignore"}:
            continue
        text = path.read_text(encoding="utf-8", errors="ignore")
        for match in FORBIDDEN_TERMS.finditer(text):
            line = text.count("\n", 0, match.start()) + 1
            issues.append(f"{path.relative_to(ROOT)}:{line}: {match.group(0)}")
    assert not issues, "发现不应保留的术语:\n" + "\n".join(issues[:20])

    for path in sorted((FIRMWARE / "src").rglob("*.c")):
        relative = path.relative_to(FIRMWARE / "src")
        assert len(relative.parts) == 2, f"C 源文件必须位于分层子目录: {relative}"
        assert not re.match(r"^\d", path.name), f"源文件名不应带编号: {relative}"
        text = path.read_text(encoding="utf-8")
        for number, line in enumerate(text.splitlines(), 1):
            if line.endswith((" ", "\t")):
                issues.append(f"{path.relative_to(ROOT)}:{number}: 行尾空白")
            if "\t" in line:
                issues.append(f"{path.relative_to(ROOT)}:{number}: 包含制表符")
        if text and not text.endswith("\n"):
            issues.append(f"{path.relative_to(ROOT)}: 缺少末尾换行")
    assert not issues, "\n".join(issues[:20])

    for path in sorted((FIRMWARE / "include").rglob("*.h")):
        text = path.read_text(encoding="utf-8")
        assert re.search(r"^#ifndef\s+\w+", text, re.M)
        assert re.search(r"^#define\s+FIRMWARE_\w+", text, re.M)
        assert re.search(r"^#endif", text, re.M)
        if text and not text.endswith("\n"):
            issues.append(f"{path.relative_to(ROOT)}: 缺少末尾换行")
        for number, line in enumerate(text.splitlines(), 1):
            if line.endswith((" ", "\t")):
                issues.append(f"{path.relative_to(ROOT)}:{number}: 行尾空白")
    assert not issues, "\n".join(issues[:20])

    asset = FIRMWARE / "assets" / "sram_init_image.bin"
    assert asset.exists() and asset.stat().st_size == 0x2110
    for forbidden in ("LPC1765" ".bin", "evi" "dence", "back" "up", "docs/" "analysis",
                      "docs/" "history", "docs/" "w8"):
        assert not (ROOT / forbidden).exists(), f"不应保留: {forbidden}"
    assert (ROOT / "hardware" / "board" / "PC6M-10_Schematic.pdf").exists()
    print("source contract ok")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
