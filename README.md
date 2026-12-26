# PC12M-2 十二相 SCR 控制板固件

本仓库是 PC12M-2 十二相 SCR 移相触发控制板的 LPC1765 裸机固件工程，包含可编译 C 源码、
链接脚本、启动代码、生成数据表、自动化测试以及烧写/发布工具。

## 功能概览

- 十二相 SCR 移相触发与十二路触发脉冲输出；
- 十二相电压/电流/反馈 ADC 采样与标定换算；
- 恒压、恒流、开环控制及 PID 闭环调节；
- 软起动、软停止、过压/欠压/过载/缺相/不平衡保护；
- 12864 LCD 中文/英文双语菜单、编码器与按键输入；
- AT24C02C EEPROM 参数保存与恢复出厂默认值；
- UART3（RS-485）Modbus RTU 从站协议（0x03/0x06/0x10）；
- 认证挑战-应答流程与永久放行定制、产品信息定制。

## 目录结构

```text
firmware/                 固件工程（源码、头文件、启动/链接、生成数据）
test/                     自动化测试（静态检查 + ELF 行为测试）
tools/                    烧写与发布辅助工具（含免安装 J-Link）
docs/                     架构、开发与编码规范
hardware/                 硬件参考资料：原理图、BOM、引脚/接线表、LCD 手册
.github/workflows/        CI 构建、测试与发布
```

## 快速开始

```bash
cd firmware && bash build.sh && cd ..
python test/run_tests.py
```

构建产物输出到 `firmware/build/`：

- `firmware.elf`：调试与测试用可执行文件
- `firmware.bin`：烧写镜像（从 Flash 0x00000000 起始）
- `firmware.hex`：Intel HEX 格式镜像
- `firmware.map`：链接映射与符号地址

详细说明见：

- [开发与构建指南](docs/DEVELOPMENT.md)
- [软件架构](docs/ARCHITECTURE.md)
- [编码规范](docs/CODING_STANDARD.md)
- [固件工程说明](firmware/README.md)
- [测试说明](test/README.md)
- [工具说明](tools/README.md)
- [硬件参考资料](hardware/README.md)
