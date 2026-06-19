# DriverStudio

DriverStudio 是一款面向电机驱动器调试的 Qt6/C++ 桌面上位机工具，用于在开发和联调阶段完成设备连接、参数读写、实时监控、波形观察、故障诊断和通信日志追踪。

项目当前聚焦 RS485/Modbus RTU 与 CAN/CANopen 调试闭环，并为后续 EtherCAT 接入保留了传输层、协议适配层和 UI 配置入口。

## 核心功能

- RS485 Modbus RTU 参数读取、单寄存器写入和多寄存器写入
- CANopen 基础通信、参数访问、Heartbeat/EMCY 监控预留
- 仿真传输模式，可在无硬件环境下运行和测试主要流程
- 实时仪表盘、趋势曲线、多通道波形窗口和工作区保存
- 主题切换、日志面板、诊断面板和原始通信帧观察能力
- 分层架构，便于扩展新的总线、协议和设备配置

## 技术栈

- C++20
- Qt6 Widgets
- CMake
- Qt Test

## 项目结构

```text
src/
  core/        基础类型、总线配置、协议通用数据结构
  transport/   串口、CAN、EtherCAT 预留和仿真传输实现
  protocol/    Modbus RTU、CANopen、EtherCAT CoE 协议适配
  service/     会话管理、命令执行、仿真数据和电机控制服务
  factory/     传输层与协议适配器工厂
  motor/       电机协议参数映射与配置
  ui/          主窗口、工作台面板、仪表盘、波形和自定义控件
tests/         Qt Test 单元测试
docs/          阶段 API、开发记录和测试记录
resource/      图标与界面资源
```

## 构建

Windows + MinGW 示例：

```powershell
cmake -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=C:/Qt/6.11.0/mingw_64
cmake --build build
```

运行测试：

```powershell
cmake --build build --target DriverStudioTests
cd build
ctest --output-on-failure
```

如果 Qt 安装路径不同，请调整 `CMAKE_PREFIX_PATH`。

## 当前状态

v1.1 阶段已完成基础架构、RS485 Modbus RTU 闭环、CAN/CANopen 基础闭环，以及仪表盘和波形相关能力。EtherCAT 当前为接口预留，真实主站通信计划在后续版本接入。

## 相关文档

- [开发规格说明](dev_doc.md)
- [Phase A API](docs/api/phase-a-api.md)
- [Phase B API](docs/api/phase-b-api.md)
- [Phase C API](docs/api/phase-c-api.md)
- [Phase D API](docs/api/phase-d-api.md)
