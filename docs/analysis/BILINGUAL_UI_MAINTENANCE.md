# 双语界面渲染维护说明（PC12M-2）

## 当前布局

- 基本参数菜单共 10 项，索引 `0..9`；语言选择是第 10 项（索引 9）。
- 原第 9 项“手动均流”继续保留；第 10 项是新增项。
- 所有完整菜单行必须覆盖 16 个 LCD 字符列；翻页时保持整行重绘。

## 数值与单位列

- 参数标签占列 `0..10`，数值域占列 `11..14`，单位固定在列 `15`。
- 四位数天然覆盖整个数值域；三位数和有符号角度只占三列，英文模式渲染后清列 `14`，中文沿用原机序列。
- 数值函数不得清列 `15`；原厂显示序列会在数值之后独立绘制 V/A/S/% 等单位。
- 英文标签与数值同行时限制在列 0..10；完整行保持 16 列。

## 中英文字形

- 8×8 原厂字库仅 36 字符；新增 `/ G J K L Q Y`，`X` 使用专用点阵，`O` 复用数字 `0`。
- 16×16 原厂字库无“语/言/择/文”；这四字在 `language_gbk_glyphs` 中扩展，“选”沿用既有菜单扩展表。
- 修改英文串后必须重新检查字形覆盖，不能只检查字符串长度。
- 中文语言菜单“10.语言选择”占 3 个 ASCII 列 + 4 个汉字（8 列）+ 5 个空格，共 16 列。
- 第 10 项的 GBK 从列 3 起按实际像素定位，跨 64 像素边界时换片选。手动均流返回时重绘第 9、10 项。

## 语言持久化

- EEPROM 地址 `0xff`，中文=0、English=1；原参数表未使用该地址。
- 上电 `ui_language_load()` 读取；语言页 SET 调用 `ui_language_save()`。
- 恢复出厂/恢复初始参数路径先写中文，再执行原厂 EEPROM 复位序列。
- 若后续参数表新增寄存器，必须先确认不会占用 0xff。

## 修改流程

1. 显示地址：PC12M-2 当前源码以原机 12p flash 地址作为 `disp_string()` 实参。
2. 英文词条：`firmware/src/15_language_strings.c`；新增显示地址后同步补充。
3. 语言页伪地址与中文串：`firmware/inc/firmware_language.h`、`firmware/src/strpool.c`、
   `tools/generation/generate_string_pool_12.py`、`firmware/src/07_state_machine.c`。
4. 字形：`firmware/src/02_lcd_display.c`。
5. 运行 `test/emulation/test_bilingual_ui.py`、完整 `test/run_tests.py`、构建和
   `tools/verification/verify_firmware_equivalence_12.py`。
6. 实机前至少检查：菜单翻页、选中反显、中英文切换、断电重启保持、恢复出厂回中文、单位列/末列残留。
