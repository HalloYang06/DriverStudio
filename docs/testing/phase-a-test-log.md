# Driver Studio v1.1 Phase A 测试日志

- 日期：2026-04-01
- 阶段：Phase A

## 1. 测试范围

1. `BusSessionConfig` JSON 往返与非法输入校验。
2. `TransportFactory` 工厂分发逻辑。
3. `SimulatedTransport` 的 open/send/receive 基础行为。

## 2. 测试用例

1. `roundTripShouldKeepCoreFields`
- 预期：配置序列化与反序列化后关键字段不变。
- 结果：通过。

2. `fromJsonShouldRejectInvalidNodeId`
- 预期：`nodeId <= 0` 时拒绝并返回错误信息。
- 结果：通过。

3. `createShouldReturnSimulationTransportInSimulationMode`
- 预期：仿真模式必定返回 `SimulatedTransport`。
- 结果：通过。

4. `createShouldReturnSpecificTransportWhenSimulationDisabled`
- 预期：非仿真模式下返回总线对应的具体传输类。
- 结果：通过。

5. `openSendReceiveShouldWork`
- 预期：仿真链路可发送并接收 ACK 帧。
- 结果：通过。

6. `receiveShouldTimeoutWhenQueueIsEmpty`
- 预期：无帧可读时返回超时。
- 结果：通过。

## 3. 结论

Phase A 骨架具备可编译、可运行、可测试基础能力，可进入 Phase B 开发。

## 4. 本次执行记录

- 构建命令：`C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phasea`
- 测试命令：`C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phasea --output-on-failure`
- 测试结果：`100% tests passed, 0 tests failed out of 1`

