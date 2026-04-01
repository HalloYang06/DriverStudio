# Driver Studio v1.1 Phase B API 说明

## 1. Modbus RTU 编解码工具

### `modbus_rtu_codec`

- `quint16 modbusCrc16(const ByteBuffer& data, int length = -1)`
- `void modbusAppendCrc(ByteBuffer* frame)`
- `bool modbusHasValidCrc(const ByteBuffer& frame)`

用途：统一 CRC16(0xA001) 计算、请求/响应附加 CRC、帧校验。

## 2. 协议层

### `ModbusRtuAdapter`

支持功能码：

- `0x03` 读保持寄存器
- `0x06` 写单寄存器
- `0x10` 写多个寄存器

请求构造约定：

- `Command.nodeId`：从站地址（1~247）
- `Command.index`：寄存器起始地址
- `Command.words`：
- `0x03`：第 1 个元素为读取数量
- `0x06`：第 1 个元素为写入值
- `0x10`：全部元素为写入数组

响应解析输出：

- `ProtocolResponse.nodeId`
- `ProtocolResponse.functionCode`
- `ProtocolResponse.words`
- `ProtocolResponse.errorCode / errorMessage`

异常码映射（部分）：`0x01/0x02/0x03/0x04/0x06`。

## 3. 会话层

### `SessionService::sendCommand`

新增行为：

- 当 `Command.nodeId == 0` 时，自动回填当前会话 `config.nodeId`。
- 当协议层构帧失败时，返回 `命令构建失败，请检查功能码和参数`。

## 4. 仿真链路

### `SimulatedTransport`

在 `busType=RS485` 时，启用 Modbus RTU 从站仿真：

- 校验请求 CRC
- 处理 `0x03/0x06/0x10`
- 返回标准 RTU 响应帧（含 CRC）
- 对非法请求返回异常帧

默认寄存器（示例）：

- `0x2000=1200`
- `0x2001=45`
- `0x2002=16`
- `0x2003=0`

## 5. UI 入口（Phase B）

`MainWindow` 新增：

- RS485 参数读写区（地址/数量/值）
- 读保持寄存器、写单寄存器、写多寄存器按钮
- 200ms 周期监控按钮
- 仿真模式开关与 nodeId 输入
