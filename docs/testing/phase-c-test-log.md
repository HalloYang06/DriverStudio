# Driver Studio v1.1 Phase C 测试日志

- 日期：2026-04-01
- 阶段：Phase C

## 1. 测试范围

1. CANopen 线帧构造与解析正确性。
2. CANopen Adapter 响应解析与错误映射。
3. CAN 仿真闭环：NMT/SDO/RPDO/TPDO/Heartbeat/EMCY。
4. RS485 Phase B 能力回归验证。

## 2. 关键用例结果

1. `buildRequestShouldGenerateParseableFrame`
- 预期：CANopen 请求帧可被 codec 反解析。
- 结果：通过。

2. `parseResponseShouldDecodeWords`
- 预期：TPDO 响应字数据可正确解码。
- 结果：通过。

3. `parseErrorResponseShouldMapMessage`
- 预期：错误码 `0x10` 映射为“SDO 对象不存在”。
- 结果：通过。

4. `nmtSdoPdoAndEmcyShouldFormClosedLoop`
- 预期：NMT->SDO写->SDO读->RPDO->TPDO->EMCY 注入/读取全流程可通。
- 结果：通过。

5. `missingObjectShouldReturnMappedError`
- 预期：读取不存在对象时返回可读错误。
- 结果：通过。

## 3. 自动化执行记录

- 配置命令：
`C:/Qt/Tools/CMake_64/bin/cmake.exe -S . -B build_phasec -G Ninja -DCMAKE_MAKE_PROGRAM=C:/Qt/Tools/Ninja/ninja.exe -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/Qt/6.11.0/mingw_64`
- 构建命令：
`C:/Qt/Tools/CMake_64/bin/cmake.exe --build build_phasec`
- 测试命令：
`C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build_phasec --output-on-failure`

测试结果：

- `1/1 Test #1: phase_c_unit_tests ... Passed`
- `100% tests passed, 0 tests failed out of 1`

## 4. 结论

Phase C 已实现 CAN/CANopen 最小闭环并通过自动化验证，可进入 Phase D 可视化体验阶段。
