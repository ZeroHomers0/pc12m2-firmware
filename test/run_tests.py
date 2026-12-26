# -*- coding: utf-8 -*-
"""PC12M-2 固件自动化测试入口。

递归执行 test/ 目录下的 test_*.py，每个模块提供 main() -> int（0 表示通过）。
"""
import importlib.util
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SUPPORT = HERE / "support"


def discover(prefixes):
    files = sorted(HERE.rglob("test_*.py"))
    if prefixes:
        files = [f for f in files if any(p in f.name for p in prefixes)]
    return files


def main():
    args = sys.argv[1:]
    sys.path.insert(0, str(SUPPORT))
    files = discover(args)
    if not files:
        print("未找到匹配的测试")
        return 1
    passed = failed = 0
    for path in files:
        name = path.stem
        spec = importlib.util.spec_from_file_location(name, path)
        module = importlib.util.module_from_spec(spec)
        try:
            spec.loader.exec_module(module)
        except Exception as exc:  # noqa: BLE001
            failed += 1
            print(f"[FAIL] {name}: import error: {exc}")
            continue
        if not hasattr(module, "main"):
            print(f"[SKIP] {name}: no main()")
            continue
        print(f"=== {name} ===")
        rc = module.main()
        if rc == 0:
            passed += 1
            print(f"[PASS] {name}")
        else:
            failed += 1
            print(f"[FAIL] {name}")
    print(f"\n[run_tests] passed {passed}/{passed + failed}")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
