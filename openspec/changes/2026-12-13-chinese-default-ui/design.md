# 设计：Native v2 默认简体中文界面

## 文案原则

1. 面向用户的说明、操作和状态统一使用简体中文。
2. ADB、USB、Wi-Fi、mDNS、TCP、Session 等必要技术词可保留；首次出现时优先提供中文语义。
3. 设备型号、服务实例、网络端点、ADB 原始状态值属于外部数据，不进行翻译或改写。
4. 错误提示采用可操作的中文摘要，不把原始命令行、配对码或未经审查的进程输出直接放入界面。
5. 当前只提供中文默认界面，不引入未被要求的语言切换入口。

## 实现边界

- QML：翻译标题、导航、卡片、字段提示、按钮和安全/性能说明。
- AppController：翻译连接状态、发现进度、mDNS 状态、无线操作状态和结果提示。
- 设备列表中的 model、serial、endpoint、serviceInstance 保持原样；USB/TCP 等传输类型采用简洁中文标签。
- 不改动 AdbClient 命令参数、配对码验证规则、mDNS endpoint gate、取消逻辑或后台线程行为。

## 验证

- 运行现有 Windows MINGW64 Release CI。
- 通过 CTest 和 QML offscreen smoke。
- 由用户在 Windows 主机上检查实际窗口尺寸、中文字体、列表截断、配对输入和连接按钮。
