# PC12M-2 固件编码规范

适用范围：`firmware/include/`、`firmware/src/`、`firmware/generated/` 下的活动源码，
以及 `test/`、`tools/` 中与固件接口直接相关的脚本。

参考约定：CMSIS-Core（启动/系统初始化/中断入口命名）、BARR-C:2018（模块前缀、文件组织、
命名）以及 MISRA C:2012 的标识符/宏使用约束；代码格式以仓库 `.clang-format` 为准。

## 1. 目录与模块

- `include/bsp/`：LPC1765 寄存器、GPIO、板级引脚定义。
- `include/common/`：公共类型、领域枚举、常量。
- `include/memory/`：固定 SRAM 状态地址映射（唯一映射头）。
- `include/{system,drivers,protocol,app}/` 与对应 `src/`：按职责划分的模块接口与实现。
- `generated/`：查表与字符串池数据文件；修改时需同步更新对应说明与测试。
- 一个模块一个 `.c` 与同名 `.h`；文件名使用小写 `snake_case`，不带数字前缀。
- 每个头文件只暴露本模块接口，禁止恢复集中声明所有函数的聚合头文件。

## 2. 命名

| 对象 | 规则 | 示例 |
|---|---|---|
| 文件/目录 | 小写 `snake_case` | `ui_state_machine.c`、`language_strings_en.c` |
| 公共函数 | `模块前缀_动作_对象()` | `display_draw_string()`、`modbus_process_frame()` |
| 模块内部函数 | `static` + 同前缀，不写入公共头文件 | `uart3_receive_frame()` |
| CMSIS 固定名前缀 | 保持约定 | `SystemInit()`、`TIMER0_IRQHandler()`、`main()` |
| 类型 | `snake_case` + `_t` | `key_code_t`、`eeprom_parameter_desc_t` |
| 枚举值/常量宏 | 全大写 + 模块语义前缀 | `KEY_CONFIRM`、`OUTPUT_ANGLE_FULL_DEG` |
| 局部变量 | 语义化 `snake_case` | `read_low`、`string_address`、`column` |
| 地址映射宏 | 小写语义名，值为 `volatile` 左值 | `parameter_control_mode` |

## 3. 硬件地址与寄存器访问

- 固定 SRAM 地址统一在 `include/memory/firmware_memory_map.h` 定义，每个宏都是 `volatile`
  左值：`#define name (*(volatile uintN_t *)0xADDRu)`；需要指针时使用 `&name`。
- 数组、缓冲区、只读表使用显式指针基址宏并注释其数组属性。
- 物理寄存器通过 `include/bsp/lpc1765_regs.h` 的结构体/宏访问，业务代码不出现裸地址。
- 访问宽度（`uint8_t`/`uint16_t`/`uint32_t`）、`volatile`、读改写顺序及有符号比较语义
  必须与硬件协议要求一致；修改后必须运行测试。
- 同一地址存在不同访问宽度时，使用带 `_byte`/`_word` 等后缀的别名宏，不得随意统一宽度。

## 4. 枚举、常量与字符串

- 枚举类型统一 `_t` 后缀；枚举取值必须与显示/协议文档一致。
- 业务代码不新增裸魔数；列号、超时、量程、串口分频、触发角系数使用命名常量。
- 显示字符串地址统一使用 `include/app/ui_strings.h` 中的 `UI_STR_*`；
  英文表维护在 `src/app/language_strings_en.c`，中文 GBK 池与覆写文本在
  `generated/ui_strings_zh_gbk.c`。
- 字符串长度不得超过 16 列（共享行带数值时遵循页面列宽限制），新增字形遵循字库格式。

## 5. 注释与格式

- 文件头说明模块职责和对外约束；函数注释说明目的、关键时序、寄存器副作用或边界条件。
- 注释只写“做什么、为什么、约束是什么”，不写开发过程日志、历史日期或来源信息。
- 难以直观理解的位操作、硬件时序、状态机分支、保护阈值计算必须写明业务含义。
- 使用 `.clang-format` 格式化 `firmware/src` 与 `firmware/include`；数据文件保持稳定格式。
- 编译要求零警告（`firmware/compiler_flags.txt`），禁止恢复已清理的警告抑制项。

## 6. 修改与验证

- 修改硬件访问、控制逻辑或参数表后，先运行 `cd firmware && bash build.sh`，再运行
  `python test/run_tests.py`。
- 测试必须覆盖修改涉及的行为或数据结构；新增公共接口时同步更新对应测试与文档。
- 不提交构建产物（`firmware/build/`）、本地备份、日志或 IDE 配置。
