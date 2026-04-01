# Driver Studio v1.1 Phase A 开发日志

- 日期：2026-04-01
- 阶段：Phase A（核心骨架）

## 1. 目标

完成 v1.1 的第一阶段基础工程能力：

- 分层目录建立
- 通信与协议接口抽象
- 工厂模式接入
- 仿真数据源接入 UI
- 自动化测试入口建立

## 2. 完成内容

1. 工程结构重构：`core / transport / protocol / factory / service / ui / tests / docs`
2. 定义并实现 `BusSessionConfig` 与 JSON 序列化。
3. 定义 `ITransport` 和 `IProtocolAdapter` 统一接口。
4. 提供实现：
- `SimulatedTransport`（可工作）
- `SerialRtuTransport`（Phase B 预留）
- `CanTransport`（Phase C 预留）
- `EthercatTransport`（v2 预留）
5. 建立 `SessionService` 作为 UI 与通信的唯一编排入口。
6. 建立 `SimulationDataSource`，驱动主界面实时 Telemetry 展示。
7. 新增 Phase A API 文档和测试文档。

## 3. 关键决策

1. 优先保证架构边界清晰，真实串口/CAN 驱动延后到对应阶段。
2. 以 `simulationMode` 统一早期联调路径，减少 UI 开发阻塞。
3. EtherCAT 在 v1.1 明确禁用，但保留完整接口入口。
4. Windows 测试阶段通过 `PATH` 注入 Qt/Mingw 运行时，保证 `ctest` 可直接运行。

## 4. 下一阶段建议

1. Phase B 接入 `QSerialPort` 与 Modbus RTU CRC/异常码。
2. 补充 RS485 读写参数闭环与参数模型校验。
3. 增加帧日志开关与错误码映射可视化。

