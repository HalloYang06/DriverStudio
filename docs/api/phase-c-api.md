# Driver Studio v1.1 Phase C API 说明

## 1. CANopen 线帧工具

### `canopen_codec`

- `quint8 canopenChecksum(const ByteBuffer&, int length = -1)`
- `ByteBuffer buildCanopenFrame(quint8 magic, const CanopenWireFrame&)`
- `bool parseCanopenFrame(const ByteBuffer&, quint8 expectedMagic, CanopenWireFrame*, QString* error = nullptr)`

说明：统一 CANopen 仿真链路中的请求/响应封包，避免 Adapter 与 Transport 重复解析逻辑。

## 2. CANopen 协议适配器

### `CanopenAdapter`

- 请求：将 `Command` 编码为 `0xCA` 魔数请求帧。
- 响应：解析 `0xCB` 魔数响应帧，提取 `nodeId/functionCode/words`。
- 错误映射：
- `0x10`：SDO 对象不存在
- `0x11`：Heartbeat 超时
- `0x12`：无 EMCY 故障
- `0x13`：CANopen 命令不支持
- `0x14`：CANopen 负载非法

## 3. 仿真链路（CAN）

### `SimulatedTransport::handleCanRequest`

已支持最小闭环命令：

- `0x01`：NMT 状态切换
- `0x40`：SDO 读取
- `0x23`：SDO 写入
- `0x20`：RPDO 写入（最小映射）
- `0x1A`：TPDO 读取（速度/位置/电流/故障位）
- `0x70`：Heartbeat 查询
- `0x81`：EMCY 注入（仿真测试桩）
- `0x80`：EMCY 读取

## 4. 会话层行为补充

### `SessionService::sendCommand`

- `nodeId` 自动回填：`Command.nodeId == 0` 时使用 `BusSessionConfig.nodeId`。
- 解析失败回传：协议层返回 `success=false` 时，自动写入 `error` 文本。

## 5. UI 操作入口（Phase C）

`MainWindow` 增加 CANopen 调试区，支持：

- NMT 启动
- SDO 读写
- RPDO 写入 + TPDO 读取
- Heartbeat 查询
- EMCY 注入/读取
- 200ms 周期 TPDO 监控
