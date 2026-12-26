# 开发与构建指南

## 1. 环境要求

- Arm GNU Toolchain 14.2.Rel1（`arm-none-eabi-gcc`）
- Python 3.12+，运行测试需要安装 `unicorn==2.1.4`
- Git Bash（Windows 下构建脚本）或 Linux shell
- 烧写时使用仓库自带的免安装 J-Link（`tools/jlink/`）

```powershell
py -3.12 -m pip install unicorn==2.1.4
arm-none-eabi-gcc --version
```

## 2. 构建固件

```bash
cd firmware
bash build.sh
```

Windows PowerShell 也可以使用：

```powershell
pwsh -NoProfile -ExecutionPolicy Bypass -File firmware/build.ps1
```

产物在 `firmware/build/`：`firmware.elf`、`firmware.hex`、`firmware.bin`、`firmware.map`。
编译必须零警告；修改硬件访问或中断相关代码后应运行完整测试。

## 3. 运行测试

```bash
python test/run_tests.py
```

测试范围包括构建产物检查、内存映射/参数表/Modbus 分派表一致性、显示字符串资源、
CRC16 与 GPIO/输入/显示字符串/PID 行为的 ELF 执行测试。测试不依赖外部文件，默认在
1 秒内完成。

## 4. 烧写固件

### 4.1 安全前置

- 断开市电、门极和功率负载，板子仅接控制电。
- P12 SWD 排针：VTref、GND、SWDIO、nRESET、SWCLK 接线正确。
- 烧写前会自动备份当前 Flash 到 `backup/`，并检查 CRP 字为 `0xFFFFFFFF`。
- 烧写完成后请**物理断电再上电**；不要用调试器驱动 nRESET 复位运行固件。

### 4.2 使用仓库烧写脚本（Windows / Git Bash）

```powershell
powershell -ExecutionPolicy Bypass -File tools\flash\flash_release.ps1 -Bin firmware\build\firmware.bin
```

```bash
bash tools/flash/flash_release.sh --bin firmware/build/firmware.bin
```

支持参数：`-Bin`/`--bin` 指定固件，`-Serial`/`--serial` 指定 J-Link 序列号，
`-DryRun`/`--dry-run` 仅做固件哈希与尺寸校验。

### 4.3 使用独立烧写工具包

`tools/flash/package_flash_tool.py` 可将烧写脚本、J-Link 与当前固件打包成
`release/flash-tool-pc12m2.zip`；目标机器解压后双击 `flash_release.bat` 即可烧写，
无需编译环境。

### 4.4 ISP 恢复通道

若应用固件占用 SWD 引脚导致连接失败，可通过 P2.10 引导脚和 UART0 进入 LPC17xx
Boot ROM ISP 模式恢复：先完整备份/擦除，再使用 `firmware/build/firmware.hex` 通过
Flash Magic 等 ISP 工具烧写。

## 5. CI 与发布

GitHub Actions 在推送/PR 时执行构建与测试并上传 `firmware/build/` 产物；
仅当 `main` 分支的构建与测试全部通过且仓库匹配时，更新 `latest` Release。
