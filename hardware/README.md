# 硬件参考资料

本目录保存 PC6M-10 控制板的板级硬件资料，供开发、调试与维修时查阅；
这些资料不参与固件构建。

## 文件

| 路径 | 内容 |
|---|---|
| `board/PC6M-10_Schematic.pdf` | 控制板电路原理图 |
| `board/PC6M-10_BOM.xlsx` | 元器件清单（BOM） |
| `board/LPC1765_U38_Pinout_Wiring.xlsx` | 主控 LPC1765（U38）引脚分配与接线表 |
| `display/PC6M-10_CYW-B12864G_Interface_Wiring.xlsx` | 12864 LCD 模块接线表 |
| `display/CYW-B12864G_Operation_Manual.docx` | LCD 模块操作手册 |
| `display/extracted/` | 上述表格/手册的文本提取版本（便于检索） |
| `reports/PC6M-10_Hardware_Analysis_Report_2026-07-14.docx` | 硬件分析报告 |
| `images/board_configuration.png` | 板级配置参考图 |

## 硬件接口速览

| 功能 | 主控引脚 / 器件 |
|---|---|
| 触发脉冲 G1–G6 | P0.17、P0.15、P0.18、P2.9、P0.19、P0.16 |
| 12 脉波扩展触发 | P2.8、P2.7、P2.6、P2.5、P0.8、P0.7 |
| 三相同步/外部中断 | EINT1/2/3 = P2.11 / P2.12 / P2.13 |
| EEPROM | AT24C02C @ 0x53，GPIO 模拟 I2C：SDA=P0.10、SCL=P0.11 |
| Modbus RTU 串口 | UART3 + ADM2483（RS-485），TX/RX = P0.0 / P0.1，方向 P1.29 |
| 继电器输出 | P0.22=RLY1 运行、P0.21=RLY2 报警、P0.20=RLY3 备用 |
| 状态指示灯 | P1.20–P1.23 |
| 主控/时钟 | LPC1765（U38，LQFP100），12 MHz 主晶振 |
| 调试接口 | P12 SWD：VTref、GND、SWDIO、SWCLK、nRESET（P2.10 为 ISP 引导脚） |
| 显示 | 12864 LCD（P1.0–P1.7 数据线，P1.24–P1.28 控制线） |

> 注：LPC1765 为 U38 主控器件型号；项目名称统一为 PC6M-10。
