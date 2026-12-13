# 设计：主界面交互与滚动修复

## 根因

- 左侧导航使用 Text，而非 Button/ItemDelegate，未配置点击事件。
- ADB 设备列表 delegate 是 RowLayout + Text，没有可交互的选择控件。
- 主内容由 ColumnLayout 和 GridLayout 直接排布，没有 Flickable 或 ScrollView；卡片总高度大于可用窗口高度时无法滚动。
- 两个 ListView 使用固定/填充布局，但列表区域需要明确可用高度，避免配对表单被压缩。

## 实现方案

1. 使用可点击的 Button 导航项，维护 selectedSection，并提供 checked/highlight 状态。
2. 为设备列表 delegate 使用 ItemDelegate，点击后记录所选设备身份（serial），并在界面上显示所选设备摘要。
3. 将总览主内容放入 Flickable，绑定 contentHeight 到内容 ColumnLayout.implicitHeight，附加垂直 ScrollBar。
4. 设备与 mDNS 列表使用明确高度与独立滚动条；设备条目可选择，mDNS 服务的连接按钮仍由现有控制器校验。
5. 音频/设置暂未实现时显示清楚的占位说明，不将其伪装为可用功能。
6. 保持 ADB 控制器、无线操作协调器和安全校验逻辑不变。

## 验证边界

离屏 QML smoke 可验证组件加载，但无法证明真实鼠标命中区域、滚轮设备行为和窗口缩放体验；这些必须由用户本机验证。
