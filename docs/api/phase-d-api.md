# Driver Studio v1.1 Phase D API 说明

## 1. Dashboard 组件容器

### `DashboardCanvas`

- `DashboardPanel* addPanel(const QString& panelId, const QString& title, QWidget* content, const QRect& initialGeometry)`
- `QVector<PanelState> panelStates() const`
- `void applyPanelStates(const QVector<PanelState>& states)`
- `void resetToDefaultLayout()`

能力：

- 面板拖拽布局
- 网格背景与网格吸附
- 面板状态导出/回填

### `DashboardPanel`

- 支持标题区拖拽
- 支持 `QSizeGrip` 缩放
- 拖拽释放后按网格对齐

## 2. Workspace 存储

### `workspace_state`

核心模型：

- `PanelState { id, geometry, visible }`
- `WorkspaceSnapshot { themeId, panels }`

接口：

- `QJsonObject workspaceToJson(const WorkspaceSnapshot&)`
- `std::optional<WorkspaceSnapshot> workspaceFromJson(const QJsonObject&, QString* error = nullptr)`
- `bool saveWorkspaceToFile(const QString& path, const WorkspaceSnapshot&, QString* error = nullptr)`
- `std::optional<WorkspaceSnapshot> loadWorkspaceFromFile(const QString& path, QString* error = nullptr)`

## 3. 主题系统

### `theme_manager`

核心接口：

- `QStringList availableThemeIds()`
- `ThemeTokens themeTokens(const QString& themeId)`
- `bool isThemeSupported(const QString& themeId)`
- `QString buildAppStyleSheet(const ThemeTokens& tokens)`

内置主题：

- `light`
- `dark`
- `engineering`

Token 覆盖：

- `colorPrimary`
- `colorWarn`
- `colorError`
- `bgSurface`
- `bgCanvas`
- `textPrimary`
- `fontFamily`
- `radiusMd`
- `spacingBase`

## 4. Dashboard 组件

### `GaugeWidget`

- 半环形仪表
- `setValue(double)` 更新指针和值

### `TrendWidget`

- 折线趋势组件
- `appendValue(double)` 追加样本并自动裁剪窗口

### `StateLampWidget`

- 状态灯组件
- `setActive(bool)` 切换在线/故障状态显示

## 5. MainWindow（Phase D）

新增能力：

- 主题切换
- 工作区保存/加载/重置
- 仪表盘组件实时绑定（速度、位置、趋势、状态灯、故障条）

## 6. MainWindow 卡片控制台 API（2026-04-02）

### 6.1 交互入口

左侧图标按钮事件：

- `onPortClicked()`
- `onConfigClicked()`
- `onMonitorClicked()`
- `onStatusClicked()`
- `onHelpClicked()`

上述入口统一驱动卡片面板切页，不再弹出独立窗口。

### 6.2 卡片控制方法

- `void showControlCard(int pageIndex, const QString& title = QString())`
- `void hideControlCard()`
- `void onControlCardAnimationFinished()`

行为说明：

1. `showControlCard`：切换 `QToolBox` 页签并执行展开动画。
2. `hideControlCard`：执行收起动画，宽度回到 0。
3. `onControlCardAnimationFinished`：动画收尾时处理可见性状态。

### 6.3 页面结构

控制卡片中的 `QToolBox` 页签：

1. `RS485参数`
2. `CANopen调试`
3. `监视与波形`
4. `界面设置`
5. `运行状态`
6. `帮助`

## 7. MainWindow 联调 UI 扩展（2026-04-03，阶段A/C）

### 7.1 新增控件与状态

- `QComboBox* baudRateCombo_`：RS485 波特率选择（默认 921600）。
- `QPlainTextEdit* serialMonitorOutput_`：串口监视文本区。
- `QComboBox* serialMonitorFilterCombo_`：串口监视过滤（ALL/TX/RX/ERROR）。
- `QPushButton* serialMonitorPauseButton_`：监视暂停/继续。
- `QPushButton* serialMonitorClearButton_`：监视清空。
- `int activeControlPage_`：当前展开卡片页记录。

### 7.2 新增接口

- `void appendSerialFrameLog(const QString& direction, const QByteArray& payload, const QString& message = QString())`
- `void toggleControlPage(int pageIndex, const QString& title)`
- `void onSerialMonitorClearClicked()`
- `void onSerialMonitorPauseClicked()`
- `void onSerialMonitorFilterChanged(int index)`

### 7.3 行为变化

1. 同页图标再次点击会收起卡片。
2. 日志图标同时切换业务日志区与串口监视区。
3. `buildConfig()` 中 RS485 波特率从 UI 下拉值读取。
4. `监视` 图标进入通道化波形页（不再指向 CANopen 调试页）。
5. 波形窗口支持多通道标题配置与通道源映射。

## 8. SessionService 原始帧回调（2026-04-03，阶段B）

### 8.1 新增类型

- `using RawFrameObserver = std::function<void(const QString& direction, const ByteBuffer& payload, const QString& message)>`

### 8.2 新增接口

- `void setRawFrameObserver(RawFrameObserver observer)`

### 8.3 回调时机

1. 发送请求帧前：`direction = "TX"`，`payload = request`。
2. 接收响应帧后：`direction = "RX"`，`payload = response`。
3. 发送/接收/解析失败：`direction = "ERROR"`，`message` 带错误信息。

## 9. SerialRtuTransport 实链路接口说明（2026-04-03，阶段B）

### 9.1 行为

- `open()`：按 `BusSessionConfig.rs485` 打开并配置 Windows COM 串口。
- `send()`：同步写入串口帧。
- `receive(timeoutMs)`：在超时时间内读取响应帧。
- `close()`：关闭串口句柄并清理状态。

### 9.2 当前平台说明

- 当前版本在 Windows 平台启用实链路实现；非 Windows 返回“未实现”。

## 10. 串口监视区能力（2026-04-03，阶段C）

- 过滤器：`ALL/TX/RX/ERROR`。
- 控制：`暂停/继续`、`清空监视`。
- 输出格式：`[时间戳] [方向] HEX | 文本说明`。
- 缓存上限：`serialMonitorMaxLines_ = 3000`。
- 性能策略：禁用自动换行，超长帧默认截断显示（保留前 256 字节）。

## 11. 通道化波形 API（2026-04-03）

### 11.1 MainWindow 新增方法

- `void onApplyChannelConfigClicked()`
- `void appendWaveformSamples(const TelemetrySnapshot& snapshot)`
- `QString channelDisplayName(int channel) const`
- `double resolveChannelValue(const TelemetrySnapshot& snapshot, const QString& source) const`

### 11.2 WaveformWindow 扩展

- `void appendSamples(const QVector<double>& values)`
- `void configureChannels(const QStringList& names)`
- 文案构造改为 Unicode 转义（避免源码编码导致的中文乱码）

### 11.3 TrendWidget 扩展

- `void setTitle(const QString& title)`

## 12. 串口自动识别与通道管理 API（2026-04-03）

### 12.1 MainWindow 端口管理

新增接口：

- `void onRefreshPortsClicked()`
- `void refreshAvailablePorts(bool keepCurrentSelection = true, bool appendLogEntry = true)`

行为说明：

1. 端口枚举按系统当前设备刷新，不再固定展示 `COM1..COM20`。
2. 刷新时默认保留用户当前输入，避免误覆盖调试配置。

### 12.2 MainWindow 通道动态管理

新增接口：

- `void onAddChannelClicked()`
- `void onRemoveChannelClicked()`
- `int activeChannelCount() const`

行为说明：

1. 通道上限扩展为 `12`，默认激活 `6` 路。
2. 通道增减后通过 `onApplyChannelConfigClicked()` 同步波形窗口配置。

### 12.3 WaveformWindow 双视图能力

扩展接口：

- `void configureChannels(const QStringList& names, const QVector<QColor>& colors = {})`
- `void setChannelRanges(const QVector<QPair<double, double>>& ranges)`
- `void appendSamples(const QVector<double>& values)`

页面结构：

1. `全通道叠加`：多通道同屏颜色区分。
2. `分通道视图`：每通道独立趋势图，支持滚动查看。

### 12.4 串口错误可读化

`SerialRtuTransport` 错误输出增强：

- 统一格式：`<业务前缀>: [Win32 <code>] <系统错误文本>`
- 适用点：`open/send/receive` 全链路。

### 12.5 编解码错误文案修复

`parseCanopenFrame(...)` 错误文案统一为 UTF-8 中文，主要包括：

- 帧长度不足
- 帧魔数错误
- 帧校验失败
- 帧长度与字数不一致

## 13. 交互式波形 API（2026-04-03）

### 13.1 WaveformWindow

当前定位：

- 单坐标轴多通道叠加窗口（VOFA 风格观察入口）。

接口：

- `void configureChannels(const QStringList& names, const QVector<QColor>& colors = {})`
- `void appendSamples(const QVector<double>& values)`
- `void appendSample(double speedRpm, double positionDeg, double currentA)`

窗口内置控制：

- `清空波形`
- `重置缩放`

### 13.2 MultiChannelTrendWidget

新增交互能力：

- `void setChannelColor(int channel, const QColor& color)`
- `QVector<QColor> channelColors() const`
- `void resetView()`
- `void setDisplayRange(double minValue, double maxValue)`
- `void clearDisplayRange()`

交互行为：

1. 鼠标悬停：显示当前样本序号和所有通道值。
2. 滚轮缩放：默认缩放 X 轴时域窗口。
3. `Ctrl + 滚轮`：缩放 Y 轴幅值窗口。
4. 数据渲染采用固定长度滚动缓存，保持原始时序观察体验。
5. 横轴窗口不再按样本数量自动压缩，仅由缩放交互控制。

### 13.3 MainWindow 通道颜色管理

新增接口：

- `void onChannelColorClicked()`
- `QVector<QColor> selectedChannelColors() const`
- `QColor channelColor(int channel) const`
- `void setChannelColorButton(int channel, const QColor& color)`

说明：

1. 监视配置表新增“颜色”列，按通道独立配置。
2. 颜色配置通过 `onApplyChannelConfigClicked()` 同步到波形窗口。
3. 颜色按钮文案固定为“颜色”，仅通过按钮底色表达通道颜色。

## 14. RS485 Modbus RTU 对齐扩展（2026-04-03）

### 14.1 协议适配层（ModbusRtuAdapter）

新增支持：

- `0x04` 读输入寄存器

行为：

1. `buildRequest()` 支持 `0x03/0x04/0x06/0x10`。
2. `parseResponse()` 支持 `0x03/0x04` 读取响应解析为 `words`。
3. 异常响应增加最小长度校验，避免越界解析。

### 14.2 MainWindow RS485 调试入口

新增槽函数：

- `void onReadInputClicked()`

新增命令行指令：

- `readi <addr> <count>` -> `functionCode = 0x04`

默认参数调整：

1. 地址默认 `0x0101`
2. 数量默认 `2`

### 14.3 仿真链路（SimulatedTransport）

RS485 仿真补充：

1. `handleRs485Request()` 新增 `0x04` 分支。
2. 引入 `inputRegisters_`，与 `holdingRegisters_` 分离。
3. 默认寄存器映射对齐 TEST1 地址区间：
- `0x0001`（03 保持寄存器）
- `0x0101/0x0103`（04 输入寄存器）
- `0x0201/0x0301`（写寄存器区）

## 15. Motor Workbench API (2026-04-13)

### 15.1 MotorControlService

Business-level single-motor control API used by the focused Motor Control workbench:

- `bool applyQuickAction(MotorQuickAction action, QString* error = nullptr)`
- `bool startMotion(const MotorMotionCommand& motion, QString* error = nullptr)`
- `bool stopMotion(QString* error = nullptr)`
- `bool refreshTelemetry(MotorTelemetry* telemetry, QString* error = nullptr)`
- `bool readTuning(ThreeLoopTuning* tuning, QString* error = nullptr)`
- `bool applyTuning(const ThreeLoopTuning& tuning, QString* error = nullptr)`

The first Modbus profile centralizes the business register map in `src/motor/modbus_motor_register_map.h`, including the tuning block `0x0401-0x0425`.

### 15.2 WaveformWorkspace

- source mode: `device_feedback` / `justfloat`
- default interaction: `6 channels`
- internal channel growth: supported beyond 6 channels
- export format: CSV
- JustFloat ingestion is scoped to the waveform workspace and is not used by the ordinary serial diagnostics log.

### 15.3 Focused Workbench Shell

- first-level workbenches: `connection`, `motor_control`, `waveform`, `diagnostics`, `logs`, `settings`
- `motor_control` is a protocol-independent business panel
- raw registers, object dictionaries, raw frames, and ordinary serial text commands belong to `diagnostics`
- workspace snapshots persist `themeId`, `accentId`, and `activeWorkbench`
