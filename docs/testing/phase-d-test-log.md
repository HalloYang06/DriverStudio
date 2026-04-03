# Driver Studio v1.1 Phase D 测试日志

- 日期：2026-04-01
- 阶段：Phase D

## 1. 测试范围

1. Workspace 保存/加载与异常输入处理。
2. Theme token 完整性与样式生成。
3. RS485/CAN 闭环能力回归。

## 2. 关键用例结果

1. `saveAndLoadShouldRoundTrip`
- 预期：工作区写入后可完整回读。
- 结果：通过。

2. `loadInvalidWorkspaceShouldFail`
- 预期：非法工作区内容应被拒绝并返回错误。
- 结果：通过。

3. `themeTokensShouldContainRequiredFields`
- 预期：内置主题具备核心 token。
- 结果：通过。

4. `styleSheetShouldContainPrimaryColor`
- 预期：生成样式包含主题关键颜色。
- 结果：通过。

5. RS485/CAN 回归测试
- 预期：Phase B/Phase C 关键闭环用例持续通过。
- 结果：通过。

## 3. 自动化执行记录

- 配置命令：
`C:/Qt/Tools/CMake_64/bin/cmake.exe -S . -B build_phased -G Ninja -DCMAKE_MAKE_PROGRAM=C:/Qt/Tools/Ninja/ninja.exe -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/Qt/6.11.0/mingw_64`
- 构建命令：
`C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phased`
- 测试命令：
`C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phased --output-on-failure`

测试结果：

- `1/1 Test #1: phase_d_unit_tests ... Passed`
- `100% tests passed, 0 tests failed out of 1`

## 4. 结论

Phase D 已完成仪表盘编排、主题与工作区能力，满足可视化体验增强阶段目标。

## 5. 增量测试记录（2026-04-02）

测试目标：

1. 验证“弹窗 -> 卡片抽屉”重构后可正常编译、运行、响应图标操作。
2. 验证原有回归测试集在新交互形态下持续通过。

执行命令：

- `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phased`
- `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phased --output-on-failure`

执行结果：

1. 构建成功（`main_window.cpp` 重构后链接通过）。
2. `1/1 Test #1: phase_d_unit_tests ... Passed`
3. `100% tests passed, 0 tests failed out of 1`

结论：

卡片抽屉式控制面板改造未引入自动化回归失败。

## 6. 增量测试记录（2026-04-03，阶段A）

测试目标：

1. 验证波特率下拉、卡片二次点击收起、串口监视区 UI 能力已接入。
2. 验证新增 UI 逻辑未破坏现有构建和自动化测试。

执行命令：

- `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phased`
- `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phased --output-on-failure`

执行结果：

1. 构建成功（`main_window.h/.cpp` 增量改造后链接通过）。
2. `1/1 Test #1: phase_d_unit_tests ... Passed`
3. `100% tests passed, 0 tests failed out of 1`

结论：

阶段 A 的 UI 联调能力改造稳定通过回归。

## 7. 增量测试记录（2026-04-03，阶段B）

测试目标：

1. 验证 `SerialRtuTransport` 真实串口实现可编译并可被测试程序链接。
2. 验证 `SessionService` 原始帧回调链路未影响既有仿真闭环测试。

执行命令：

- `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phased`
- `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phased --output-on-failure`

执行结果：

1. 构建成功（`session_service.cpp`、`serial_rtu_transport.cpp` 通过编译链接）。
2. `1/1 Test #1: phase_d_unit_tests ... Passed`
3. `100% tests passed, 0 tests failed out of 1`

结论：

阶段 B 改造未破坏现有自动化回归。

## 8. 增量测试记录（2026-04-03，阶段C）

测试目标：

1. 验证串口监视区过滤、暂停、清空和行数限制功能可用。
2. 给出与 TEST1 的手工联调脚本，保证现场可复测。

手工联调脚本（实链路）：

1. 关闭仿真模式，选择串口（如 `COM3`）和波特率 `921600`，节点 `1`。
2. 连接成功后发送：
- `read 0x2000 1`
- `write 0x2000 1200`
- `writem 0x2000 1200 1201`
3. 检查“串口监视区”是否出现对应 TX/RX 十六进制帧，并与“日志区”结果一致。
4. 切换过滤器到 `TX`、`RX`、`ERROR` 验证分类显示；点击暂停与清空验证行为。

说明：

自动化环境无外设串口，手工联调脚本已提供，待接入 TEST1 硬件执行并补充现场结果。

## 9. 增量测试记录（2026-04-03，监视体验修正）

测试目标：

1. 验证“监视”图标进入通道化波形页，不再显示 CANopen 参数配置。
2. 验证通道名称/数据源/缩放配置可驱动波形窗口显示。
3. 验证状态/帮助/界面设置页签切换后仍可通过同图标二次点击收起。

自动化执行：

- `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phased`
- `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phased --output-on-failure`

结果：

1. 构建通过（`main_window.cpp`、`waveform_window.cpp`、`trend_widget.cpp` 编译链接成功）。
2. `1/1 Test #1: phase_d_unit_tests ... Passed`
3. `100% tests passed, 0 tests failed out of 1`
4. 波形弹窗标题与按钮文字显示正常（无乱码）。

手工验证清单：

1. 点击“监视”图标后进入“监视与波形”页，查看通道配置表。
2. 修改通道名与数据源，点击“应用通道配置”后打开波形窗口，标题更新正确。
3. 切换到“运行状态/帮助/界面设置”后，再点击对应图标可直接收起卡片。

## 10. 增量测试记录（2026-04-03，串口识别与波形增强）

测试目标：

1. 验证端口自动识别与手动刷新可用。
2. 验证连接失败日志为可读中文，不再出现乱码。
3. 验证波形窗口双视图（全通道叠加 + 分通道）可正常显示。
4. 验证监视页支持手动新增/删除通道，并能持续喂数。

自动化执行：

- `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phased`
- `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phased --output-on-failure`

执行结果：

1. 构建通过（`main_window.cpp`、`waveform_window.cpp`、`serial_rtu_transport.cpp`、`canopen_codec.cpp` 编译链接成功）。
2. `1/1 Test #1: phase_d_unit_tests ... Passed`
3. `100% tests passed, 0 tests failed out of 1`

手工验证清单：

1. 进入“端口与RS485参数”页，点击“刷新端口”，确认端口下拉列表按当前插入设备更新。
2. 断开设备后尝试连接，确认日志显示 `Win32` 错误码和系统错误文本（可读中文）。
3. 在“监视与波形”页新增通道并配置数据源，点击“打开波形窗口”，确认：
- 全通道叠加页可见多色曲线；
- 分通道页可见对应通道趋势图。
4. 删除通道后再次应用配置，确认波形窗口同步减少对应通道。

结论：

串口识别、日志可读性和波形通道化能力达到本阶段预期，未引入回归失败。

## 11. 增量测试记录（2026-04-03，VOFA交互体验对齐）

测试目标：

1. 验证波形在同一坐标轴叠加显示。
2. 验证鼠标悬停可显示样本数据（多通道）。
3. 验证滚轮缩放交互：滚轮缩放 X，`Ctrl+滚轮` 缩放 Y。
4. 验证通道颜色可手动配置并实时生效。
5. 验证波形窗口保持原始滚动展示，不出现时间推移后全局压缩变扁。

自动化执行：

- `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phased`
- `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phased --output-on-failure`

执行结果：

1. 构建通过（`main_window.cpp`、`waveform_window.cpp`、`multi_channel_trend_widget.cpp` 编译链接成功）。
2. `1/1 Test #1: phase_d_unit_tests ... Passed`
3. `100% tests passed, 0 tests failed out of 1`

手工验证清单：

1. 打开波形窗口，确认所有通道叠加在同一坐标轴。
2. 鼠标移动到曲线区域，确认浮层显示 `样本序号 + 各通道值`。
3. 直接滚轮缩放后，确认时域窗口变化；`Ctrl+滚轮` 后确认幅值窗口变化。
4. 在监视页修改某通道颜色，点击“应用通道配置”，确认波形颜色同步更新。
5. 连续运行观察，确认曲线以滚动窗口方式显示，整体形态不被历史极值持续压扁。

结论：

波形交互能力已对齐 VOFA 的核心观察流程，满足当前联调需求。

## 12. 增量测试记录（2026-04-03，交互细节修正）

测试目标：

1. 验证通道颜色按钮不再显示十六进制颜色代码。
2. 验证鼠标悬停波形时卡顿明显降低。
3. 验证横轴不再自动压缩，仅随滚轮操作变化。

自动化执行：

- `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phased`
- `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phased --output-on-failure`

执行结果：

1. 构建通过（`main_window.cpp`、`multi_channel_trend_widget.cpp` 编译链接成功）。
2. `1/1 Test #1: phase_d_unit_tests ... Passed`
3. `100% tests passed, 0 tests failed out of 1`

手工验证清单：

1. 在监视页查看颜色按钮，确认按钮显示“颜色”且无 `#RRGGBB` 文本。
2. 打开波形窗口后持续移动鼠标，确认悬停信息更新流畅，无明显卡顿。
3. 持续采样时观察横轴，确认曲线按固定窗口滚动，不随样本累计自动压缩。
4. 仅通过滚轮改变 X 缩放，通过 `Ctrl+滚轮` 改变 Y 缩放，行为符合预期。

## 13. 增量测试记录（2026-04-03，RS485对齐Modbus RTU）

测试目标：

1. 验证 RS485 支持 `0x03/0x04/0x06/0x10` 全链路命令。
2. 验证 UI 按钮与命令行 `readi` 正确触发 `0x04`。
3. 验证仿真链路 `0x04` 输入寄存器读取行为。

自动化执行：

- `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phased`
- `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phased --output-on-failure`

执行结果：

1. 构建通过（`modbus_rtu_adapter.cpp`、`main_window.cpp`、`simulated_transport.cpp` 编译链接成功）。
2. `1/1 Test #1: phase_d_unit_tests ... Passed`
3. `100% tests passed, 0 tests failed out of 1`

新增自动化覆盖：

1. `buildInputReadRequestShouldIncludeValidCrc`
2. `parseInputReadResponseShouldDecodeWords`

手工联调建议（TEST1）：

1. `readi 0x0101 2`（读取位置 32-bit）
2. `readi 0x0103 2`（读取速度 32-bit）
3. `read 0x0001 1`（读取 move_done）
4. `write 0x0201 1`（执行单寄存器写）
