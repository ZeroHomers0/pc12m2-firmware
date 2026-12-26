# PC12M-2 固件架构

## 1. 工程结构

```text
firmware/
├── build.sh / build.ps1 / Makefile   构建入口，产物写入 build/
├── compiler_flags.txt                共用编译选项
├── linker/lpc1765.ld                 Flash/SRAM/CRP 链接布局
├── startup/                          向量表、复位入口、SRAM 初始化镜像
├── assets/sram_init_image.bin        SRAM0 初始化数据（0x2110 B）
├── include/
│   ├── bsp/                          LPC1765 寄存器、GPIO 与引脚定义
│   ├── common/                       公共类型与领域常量
│   ├── memory/                       固定 SRAM 状态地址映射
│   ├── system/                       系统时钟、看门狗、节拍、延时
│   ├── drivers/                      LCD、I2C、ADC、UART3、TIMER/EINT
│   ├── protocol/                     CRC16、Modbus RTU
│   └── app/                          输入、菜单、参数、输出级、闭环、认证、语言
├── src/                              与 include/ 对应的模块实现
└── generated/                        字符串池与 CRC 查表数据
```

## 2. 启动流程

`startup/startup_lpc1765.s` 提供 Cortex-M3 向量表与 `Reset_Handler`：

1. 将链接在 `.fw_image` 处的 SRAM 初始化镜像（`startup/data_image.s`）拷贝到 SRAM0
   基址 `0x10000000`（长度 `0x2110` 字节）；
2. 清零 SRAM0 的 `.bss` 区域（`0x10002110`–`0x100029A0`）；
3. 拷贝本固件 `.data` 并清零 `.bss`（位于 SRAM1）；
4. 跳转 `main()`。

链接脚本 `linker/lpc1765.ld` 规定：

- Flash：`0x00000000`，256 KiB；`0x2FC` 保留 `0xFFFFFFFF`（代码读保护字）。
- SRAM0：`0x10000000`，32 KiB，供固定地址状态区与初始化镜像使用。
- SRAM1：`0x2007C000`，16 KiB，供编译期全局变量和运行期数据使用。
- 初始栈顶 `_estack = 0x100029A0`。

## 3. 模块职责

| 模块 | 职责 |
|---|---|
| `src/system/clock.c` | `SystemInit()`：主晶振、PLL0/PLL1 与系统时钟配置 |
| `src/system/delay.c` | 启动稳定延时与短忙等延时 |
| `src/system/system_tick.c` | TIMER0 系统节拍初始化与节拍中断 |
| `src/drivers/watchdog.c` | 看门狗初始化、喂狗与超时中断 |
| `src/drivers/timer.c`、`src/drivers/exti.c` | TIMER1/2、EINT1/2/3 外设初始化 |
| `src/app/main.c` | 启动初始化序列与周期主循环 |
| `src/bsp/gpio.c` | 引脚方向/电平配置、输入方向初始化、继电器/LED 控制 |
| `src/bsp/nvic.c` | NVIC 中断使能 |
| `src/drivers/lcd.c`、`src/drivers/lcd_bus.c`、`src/drivers/lcd_resources.c` | 12864 LCD 文本/数值渲染、总线时序初始化与字库资源 |
| `src/drivers/i2c.c` | GPIO 模拟 I2C 与 AT24C02C EEPROM 读写 |
| `src/drivers/adc.c` | ADC0 采样、六通道轮转、平均与标定换算 |
| `src/drivers/uart3.c` | UART3 初始化、RS-485 方向控制、收发与超时管理 |
| `src/protocol/crc16.c` | Modbus CRC16 查表计算 |
| `src/protocol/modbus_registers.c` | Modbus 保持寄存器读写分派与参数槽映射（表下标 = 协议地址 - 1） |
| `src/protocol/modbus_server.c` | Modbus RTU 从站帧解析、CRC 校验、读与多寄存器写 |
| `src/protocol/modbus_write_single.c` | Modbus 单寄存器写参数校验与分发 |
| `src/app/input.c` | 面板/端子输入扫描、编码器解码、去抖与联锁检查 |
| `src/app/ui_state_machine.c`、`src/app/ui_pages_*.c` | 人机界面公共状态更新、主入口分发与各页面处理 |
| `src/app/parameters.c` | EEPROM 双银行配置加载与 57 项参数同步 |
| `src/app/output_stage.c`、`src/app/output_protection.c`、`src/app/output_phase.c` | 输出级主流程、保护检查与相位/外部中断处理（含 TIMER1 脉冲扫描） |
| `src/app/closed_loop.c` | 分段增益 PID 计算与节流缓存 |
| `src/app/auth.c` | 1-Wire 认证挑战、超时与重试循环 |
| `src/app/frequency_adjust.c` | 联锁页频率微调与 EEPROM 同步 |
| `src/app/language.c`、`language_strings_en.c` | 中英文界面语言设置与英文文本表 |
| `generated/ui_strings_zh_gbk.c` | 中文 GBK 显示字符串池、菜单/产品信息覆写文本 |
| `generated/crc16_tables.c` | Modbus CRC16 标准查表数据 |

## 4. 内存与数据约定

- 所有固定 SRAM 状态与参数在 `include/memory/firmware_memory_map.h` 中按名称集中定义。
- 标量状态宏均为 `volatile` 左值表达式：`#define name (*(volatile uintN_t *)0xADDRu)`；
  需要地址时使用 `&name`。数组/缓冲区使用显式指针宏。
- 同一地址存在字节/字两种访问时，使用带宽度后缀的别名（如
  `output_enable_state` 与 `output_enable_state_word`），保持与原访问宽度一致。
- 外设寄存器通过 `include/bsp/lpc1765_regs.h` 中的寄存器结构体和访问宏操作。
- 界面显示字符串通过 `include/app/ui_strings.h` 中的 `UI_STR_*` 地址标识选择，
  `ui_string_resolve()` 根据当前语言返回对应显示文本指针。
- EEPROM 参数通过 `eeprom_parameter_desc_t` 描述表集中管理，读写统一经过 `i2c_*`
  与参数同步模块。
- Modbus 从站支持功能码 `0x03`（读 0x00–0x3E）、`0x06`/`0x10`（写 0x00–0x3D）与异常应答。

## 5. 错误处理与运行状态

- 过压、欠压、过流、缺相等保护在 `output_protection.c` 中更新 `output_fault_flags`（统一使用 `FAULT_*` 位名）。
- 故障状态触发安全输出（关断触发脉冲、置继电器报警、关闭运行指示），
  并按页面对应故障代码显示。
- 看门狗超时计数用于运行监控；主循环与初始化流程在关键节点喂狗。
- 参数修改后由 `parameters_sync_to_eeprom()` 写入 EEPROM；首次上电使用默认参数。
