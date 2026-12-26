# PC12M-2 固件工程

本目录为 PC12M-2（十二相）LPC1765 裸机固件源码。工程按标准嵌入式 C 分层组织，包含
应用、协议、驱动、板级支持与外设寄存器定义。

## 目录结构

```text
firmware/
├── build.sh / build.ps1 / Makefile   构建入口（产物写入 build/）
├── compiler_flags.txt                共用编译选项
├── linker/lpc1765.ld                 Flash/SRAM/CRP 链接布局
├── startup/                          启动向量、Reset_Handler、SRAM 初始化镜像
├── assets/sram_init_image.bin        SRAM0 初始化数据镜像
├── include/
│   ├── bsp/                          LPC1765 寄存器、GPIO、板级引脚定义
│   ├── common/                       公共类型与领域常量
│   ├── memory/                       固定 SRAM 状态地址映射
│   ├── system/                       时钟、看门狗、系统节拍、延时
│   ├── drivers/                      LCD、I2C、ADC、UART3、TIMER/EINT
│   ├── protocol/                     CRC16、Modbus RTU
│   └── app/                          输入、菜单、参数、输出级、闭环、认证、语言
├── src/                              对应模块实现
├── generated/                        字符串池与 CRC 查表数据
└── build/                            构建产物（不入库）
```

## 构建

需要 Arm GNU Toolchain 14.2.Rel1（`arm-none-eabi-gcc`）。

```bash
cd firmware
bash build.sh
```

PowerShell：

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File firmware/build.ps1
```

产物：`firmware/build/firmware.elf`、`firmware.hex`、`firmware.bin`、`firmware.map`。
编译要求零警告。

## 测试

在仓库根目录运行：

```bash
python test/run_tests.py
```

## 说明

- 编码规范见 `../docs/CODING_STANDARD.md`，架构说明见 `../docs/ARCHITECTURE.md`。
- 启动与链接细节见 `startup/`、`linker/` 内注释。
- 生成数据文件的格式与含义见 `generated/` 对应文件头部说明。
- 初始栈顶 `_estack=0x100029A0`，SRAM 初始化镜像大小 `0x2110` 字节。
