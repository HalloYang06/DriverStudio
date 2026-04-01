# Driver Studio v1.1 Phase C 开发日志

- 日期：2026-04-01
- 阶段：Phase C（CAN/CANopen 闭环）

## 1. 阶段目标

1. 完成 CANopen 最小闭环（NMT、SDO、PDO、Heartbeat、EMCY）。
2. 提供可操作 UI 调试入口。
3. 保持与 Phase A/B 一致的分层边界和可测试性。

## 2. 本阶段完成内容

1. 新增 `canopen_codec`，统一 CANopen 线帧编解码。
2. 重构 `CanopenAdapter`，实现请求构造、响应解析和错误码映射。
3. 扩展 `SimulatedTransport`：实现 CAN 仿真从站逻辑与对象字典。
4. `SessionService` 增加协议失败错误透传。
5. `MainWindow` 增加 CANopen 调试面板和 TPDO 周期监控。
6. 测试集扩展到 CANopen 编解码和 CAN 闭环用例。

## 3. 关键设计决策

1. 使用统一 wire frame（`0xCA/0xCB`）隔离仿真传输细节，降低后续替换真实 CAN 驱动成本。
2. EMCY 注入命令 `0x81` 作为测试桩，仅用于仿真阶段故障回归。
3. TPDO 数据采用动态生成（基于 RPDO/对象字典），满足最小监控闭环需求。

## 4. 下一阶段建议

1. Phase D：接入 Dashboard 可视化组件与工作区保存加载。
2. 把 CANopen 命令常量提炼为集中枚举，降低魔数维护成本。
3. 增补真实链路前的重连/超时/并发场景压力测试。
