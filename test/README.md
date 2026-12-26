# 固件自动化测试

## 运行

```bash
python test/run_tests.py
```

测试默认在 1 秒内完成，只依赖 Python 3.12+ 与 `unicorn==2.1.4`，不依赖外部固件镜像。

## 测试模块

| 文件 | 覆盖内容 |
|---|---|
| `test_build_artifacts.py` | 构建产物存在性、向量表/栈顶/CRP 配置与关键符号 |
| `test_crc16.py` | CRC16 查表数据与固件 CRC16 函数计算 |
| `test_firmware_behavior.py` | GPIO 输出、输入联锁、显示字符串解析、语言切换、PID 节流/钳位与分段除数边界 |
| `test_memory_map.py` | 固定内存映射定义与 57 项 EEPROM 参数表（枚举地址/宽度）一致性 |
| `test_modbus_tables.py` | Modbus 协议常量、寄存器地址枚举、读写分派表与内存映射一致性 |
| `test_modbus_behavior.py` | Modbus 帧读写、多寄存器写、异常响应、CRC 校验与帧门控行为 |
| `test_display_resources.py` | 中英文显示字符串资源、长度、翻译覆盖与产品信息定制 |
| `test_source_contract.py` | 源码目录结构、格式与术语约束、硬件参考资料存在性 |
| `support/firmware_runner.py` | 公共 ELF 加载、符号解析与函数调用辅助 |
