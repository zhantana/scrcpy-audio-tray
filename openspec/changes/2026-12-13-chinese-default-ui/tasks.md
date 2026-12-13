# 任务清单

- [x] 1. 记录默认简体中文界面的范围、文案原则和验收标准。
- [x] 2. 将 Native v2 主窗口 QML 的用户可见文案改为简体中文。
- [x] 3. 将 AppController 的连接、发现、mDNS 和无线操作状态改为简体中文。
- [x] 4. 确认设备型号、服务实例、端点、协议标识和配对码等技术数据未被翻译或改写。
- [ ] 5. 运行 Windows MINGW64 Release 构建、CTest 和 QML 离屏 smoke，并记录证据。
- [x] 6. 检查 legacy v1 与 C# v2 受保护目录未被修改。
- [ ] 7. 用户在 Windows 主机上验证实际界面、字体、布局和无线配对/连接交互。

## 验收边界

CI 只能证明构建、自动化测试和离屏 QML 加载通过，不能代替用户本机的实际界面检查，也不能代替真实 Android 设备无线配对/连接验收。未取得用户反馈前，任务 7 保持未完成。


## 当前实施记录

- 已完成 QML 主窗口文案中文化，以及 AppController 的连接/发现/mDNS/无线操作状态中文化。
- 对设备发现失败提示改为脱敏的中文摘要；不再把原始发现错误直接展示给用户。
- 设备型号、ADB 原始设备状态、mDNS service instance、service type、endpoint 和六位配对码的传递语义保持不变。
- 从实施前检查点 `586488f5dc0ae351d2dbbe488b3f17b35c05c611` 比较至 `3d7c1424e43f7d23f8b45990731df42a7e3957ca`，变更仅涉及本 OpenSpec 目录与 `src/native-v2/**`；未修改 `legacy/**` 或 `src/PhoneAudioTray/**`。
- Windows CI 尚在执行/等待对最终源码提交的验证；用户本机界面检查仍待执行。
