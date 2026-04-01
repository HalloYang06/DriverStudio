# Driver Studio v1.1 Phase A API 说明

## 1. 核心配置模型

### `BusSessionConfig`

- 作用：统一管理 RS485/CAN/EtherCAT 会话参数，并支持 JSON 序列化。
- 关键字段：
- `busType`：`RS485 | CAN | EtherCAT`
- `nodeId`：节点地址
- `requestTimeoutMs`：请求超时
- `retryCount`：重试次数
- `autoReconnect`：自动重连
- 子配置：`rs485`、`can`、`ethercat`

主要接口：

- `QJsonObject toJson() const`
- `static std::optional<BusSessionConfig> fromJson(const QJsonObject&, QString* error = nullptr)`

## 2. 通信层接口

### `ITransport`

- `bool open(const BusSessionConfig&, QString* error = nullptr)`
- `void close()`
- `bool send(const ByteBuffer&, QString* error = nullptr)`
- `std::optional<ByteBuffer> receive(int timeoutMs, QString* error = nullptr)`
- `LinkHealth health() const`

实现状态（Phase A）：

- `SimulatedTransport`：已实现，可用于联调。
- `SerialRtuTransport`：接口桩（Phase B 实装）。
- `CanTransport`：接口桩（Phase C 实装）。
- `EthercatTransport`：保留接口（v2 规划）。

## 3. 协议适配接口

### `IProtocolAdapter`

- `ByteBuffer buildRequest(const Command&) const`
- `ProtocolResponse parseResponse(const ByteBuffer&) const`
- `RawError mapError(const RawError&) const`

实现状态（Phase A）：

- `ModbusRtuAdapter`：基础帧构造/解析骨架。
- `CanopenAdapter`：基础帧构造/解析骨架。
- `EthercatCoeAdapter`：禁用态返回（v2 规划）。

## 4. 工厂层

### `TransportFactory`

- `static std::unique_ptr<ITransport> create(BusType busType, bool simulationMode)`

说明：`simulationMode=true` 时强制返回 `SimulatedTransport`，用于早期联调和自动化测试。

### `ProtocolAdapterFactory`

- `static std::unique_ptr<IProtocolAdapter> create(BusType busType)`

## 5. 服务层

### `SessionService`

- 作用：统一串联 Transport + Adapter，避免 UI 直接操作通信句柄。
- 主要接口：
- `bool start(const BusSessionConfig&, bool simulationMode, QString* error = nullptr)`
- `void stop()`
- `bool sendCommand(const Command&, ProtocolResponse* response, QString* error = nullptr)`
- `bool isRunning() const`
- `LinkHealth health() const`

## 6. 仿真数据源

### `SimulationDataSource`

- 作用：输出可视化联调数据（速度/位置/电流/故障位）。
- 接口：`TelemetrySnapshot next()`

