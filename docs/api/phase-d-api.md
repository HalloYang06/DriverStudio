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
3. `界面与波形`
4. `运行状态`
5. `帮助`

## 7. MainWindow 联调 UI 扩展（2026-04-03，阶段A）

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

## 7. MainWindow 联调 UI API（2026-04-03，阶段A）

### 7.1 新增控件与状态

- `QComboBox* baudRateCombo_`：RS485 波特率下拉。
- `QPlainTextEdit* serialMonitorOutput_`：串口原始打印区。
- `QComboBox* serialMonitorFilterCombo_`：串口监视过滤（ALL/TX/RX/ERROR）。
- `QPushButton* serialMonitorPauseButton_`：串口监视暂停/继续。
- `QPushButton* serialMonitorClearButton_`：清空串口监视。
- `int activeControlPage_`：当前卡片页索引。

### 7.2 新增方法

- `void appendSerialFrameLog(const QString& direction, const QByteArray& payload, const QString& message = QString())`
- `void toggleControlPage(int pageIndex, const QString& title)`

### 7.3 新增槽函数

- `onSerialMonitorClearClicked()`
- `onSerialMonitorPauseClicked()`
- `onSerialMonitorFilterChanged(int index)`
