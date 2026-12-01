# PC12M-2 双语菜单固件（2026-12-01）

## 分支与范围

- 基线：`firmware-menu-display-2026-11-13`
- 新分支：`firmware-bilingual-menu-2026-12-01`
- 参考实现：旧分支 `firmware-bilingual-ui-2026-09-19`（仅作实现方式参考）
- 中英对照参考：`D:\code\LPC1765FBD100\交付_语言选择固件补丁_旧版_20261201_0927`
  - 未采用其“开屏页选择语言”方案；
  - 语言选择按旧双语分支方式，作为基本参数菜单第 10 项（索引 9）；
  - 采用其 145 条“OK”英文词条，按本仓当前地址与定制文案重新落表。

本批只做代码与模拟验证，不包含烧写和实机验证。

## 用户可见行为

- 默认仍为中文；中文模式下原有字符串、菜单逻辑、参数逻辑不变。
- 基本参数菜单由 9 项扩展为 10 项：
  - 第 10 项为“10.语言选择 / 10.LANGUAGE”；
  - 原第 9 项“9.手动均流”保留。
- 语言页：
  - UP/DOWN 在“中文 / ENGLISH”之间切换；
  - SET 保存并返回基本参数第 10 项；
  - BACK 不保存直接返回；
  - 约 5000 拍无操作超时回主屏。
- 语言保存在 EEPROM 地址 `0xff`（原参数表未使用该地址）；上电由 `ui_language_load()` 读取。
- 恢复出厂/恢复初始参数路径会先把语言写回中文，再执行原厂 EEPROM 复位序列。
- 英文模式下，`disp_string()` 的原显示地址经 `strpool_map()` 命中英文表；未收录的 ASCII/空格/单位地址自动回退原厂字节，避免漏译导致空白。

## 实现结构

| 文件 | 作用 |
|---|---|
| `firmware/inc/firmware_language.h` | 语言常量、EEPROM 地址、语言页伪字符串地址、接口声明 |
| `firmware/src/14_language.c` | `ui_language_load/save/get`，EEPROM 0xff 持久化 |
| `firmware/src/15_language_strings.c` | 149 条地址→英文串：145 条交付清单 OK 词条 + 4 个语言页伪地址 |
| `firmware/src/strpool.c` | 字符串池映射后追加 `ui_language_translate()`；语言页中文串内嵌 |
| `firmware/src/02_lcd_display.c` | 补充英文 8×8 字形 `/GJKLQY`、X 专用字形、O 复用数字 0；补充“语言择文”汉字 |
| `firmware/src/07_state_machine.c` | 基本参数第 10 项、语言页按键/超时、状态监视标题英文居中和复位回中文 |
| `tools/generation/generate_string_pool_12.py` | 同步生成语言伪串映射与翻译钩子 |
| `test/emulation/test_bilingual_ui.py` | 字符串映射、字形宽度、语言页按键与 EEPROM 0xff 执行级契约 |

## 中英对照适配

交付清单中标记 `KEEP(original)` 的 13 个 ASCII/空格/单位地址不进入英文表，仍由原厂字库渲染。其余 145 条全部进入 `15_language_strings.c`，包括：

- `9.αmin限制` → `9.AMIN LIM`
- `10主从移相` → `10.PH SFT:`
- `16αmax限制` → `16.AMAX LIM`
- `11αmax限制` → `11.AMAX LIM`
- `6.同步参数校准` / `同步校准` → `6.SYNC CAL` / `SYNC CAL`
- `模选 / 解限` → `MODE / FREE`
- `远程 / 面板 / 瞬动 / 保持` → `REM / PAN / JOG / HOLD`
- 产品信息：`MODEL:PC12M-2 / VER:V2.0 / MFR:XIANPOWER / TEL:02984205750`

## 字形

原厂紧凑 8×8 字库只有 36 个字符，英文界面新增：

- `/ G J K L Q Y`：新增点阵；
- `X`：沿用本仓既有 X 扩展点阵；
- `O`：复用原字库数字 `0`；
- 其余大写字母、数字、`% : . + - , *` 均已在原字库中。

16×16 汉字新增“语、言、择、文”；“选”已在既有菜单扩展字形中，不重复添加。

## 2026-12-02 实屏反馈修复

- 移植旧分支 `435ba3b` 的跨控制器奇数列画法，仅用于第 10 项。句点保留在列 2，四个汉字覆盖列 3–10，后五列统一清理。
- 移植 `25381e5` 的手动均流返回重绘。返回后第 9 项反显，第 10 项正常显示。当前末页绘制用 16 列行，保留原导航绘制节奏。
- 英文三位数及有符号角度按 `fe1bc68` 清理列 14 并保留列 15 的单位。英文保护页入口按 `b7f8dbe` 复用整页格式。8 列故障标题从列 4 居中。
- 新专项复现旧构建的第 10 项像素列错误，并覆盖新构建的正显/反显、手动均流返回和短数值末列。新版待烧写后实屏复测。

## 验证结果

- 构建：`text 69580 / data 6312 / bss 2196`，`firmware.bin` 76452 B；
- SHA-256：`081DDC6A4FF9F36DFA8D4459ED05791C54D3C3036C6F7FE641B700A61D9AB167`；
- 英文密码提示为 `PWD:`，六个占位符与原输入列 7–12 对齐。双语专项验证六个星号覆盖后标签保持完整。
- `tools/verification/verify_firmware_equivalence_12.py`：VECTOR、PIN_CONFIG、GPIO2_INIT、AUTH_CHALLENGE、GPIO_OUTPUTS_SET、RELAY_DIRECT、TIMER0/1/2、WDT、UART3、TIMER1_MATRIX 972、CRC_MATRIX 5、MODBUS_REGS 65/320、CLOSED_LOOP、OUTPUT_STAGE_MATRIX 36、限流矩阵 84/162、RUN_STOP_PRESET、STATE_MACHINE_MATRIX 130、DISPLAY_MATRIX 106、DISPLAY_FULL_EXEC 4、DEBOUNCE、AUTH、XO_FONT、MISC 等全部 PASS；
- `test/emulation/test_bilingual_ui.py`：149 条英文映射逐条执行、中文抽样映射、语言页 UP/DOWN/SET/BACK、EEPROM 0xff 保存、菜单入口与返回路径全部 PASS；
- 英文密码排版修复前，全量 `test/run_tests.py` 59/59 通过。

为接纳本批授权改动，同步修正了测试工具中的纯验证问题：

- 主链测试剔除启动时新增的 EEPROM 0xff 读取事件；
- 密码复位测试跳过授权语言保存，继续核对原厂 EEPROM 事件顺序；
- 擦除测试的新固件延时地址改用 `SYMS["i2c_delay"]`，不再硬编码；
- 运行恢复测试自行加入 emulation 目录，避免裸模块名导入依赖外部 PYTHONPATH；
- strpool 覆盖门禁识别 4 个语言页伪字符串。

## 授权偏离与未验证项

有意偏离原 BIN：

1. 基本参数新增第 10 项语言选择；
2. 英文模式替换显示串并新增英文/汉字点阵；
3. 上电多一次 EEPROM 0xff 读取；恢复出厂多一次 0xff 语言写入；
4. 状态监视页英文标题按 12 列居中到列 2。

未验证/未关闭：

- 未烧写、未实机；
- 英文 8×8 点阵的实际 LCD 观感（尤其 `/ Q Y`）需实屏确认；
- 未做全状态、全中断交错或真实硬件量化等价证明；
- EEPROM 0xff 的长期保持特性按 AT24C02C 256 字节地址空间设计，但未做真实掉电保持试验。
