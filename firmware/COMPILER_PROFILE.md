# 固件编译配置

`compiler_flags.txt` 是 Makefile、build.sh 与 build.ps1 共用的编译选项来源，
各构建入口只补充自己的链接参数，避免多套脚本产生差异。

当前警告门槛：

- `-Wall`、`-Wextra`：基础问题与可疑构造；
- `-Wshadow`：避免局部变量遮蔽全局/外层变量；
- `-Wstrict-prototypes`、`-Wmissing-prototypes`：公共接口必须带明确原型；
- `-Wundef`：禁止条件编译依赖未定义宏；
- `-Wno-parentheses`：允许 `a + b & mask` 这类验证过的位运算写法，避免样式噪声。

代码格式以仓库根目录 `.clang-format` 为准，`firmware/src` 与 `firmware/include`
应保持格式化状态。编译输出必须零警告；修改硬件访问或中断逻辑后需运行完整测试。
