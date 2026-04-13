cmake_minimum_required(VERSION 3.21)
project(DriverStudio VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Test)

set(DRIVER_STUDIO_SOURCES
    resource/app_icons.qrc
    src/main.cpp
    src/core/bus_session_config.cpp
    src/core/bus_types.cpp
    src/core/canopen_codec.cpp
    src/core/modbus_rtu_codec.cpp
    src/transport/serial_rtu_transport.cpp
    src/transport/can_transport.cpp
    src/transport/ethercat_transport.cpp
    src/transport/simulated_transport.cpp
    src/protocol/modbus_rtu_adapter.cpp
    src/protocol/canopen_adapter.cpp
    src/protocol/ethercat_coe_adapter.cpp
    src/factory/transport_factory.cpp
    src/factory/protocol_adapter_factory.cpp
    src/motor/modbus_motor_protocol_profile.cpp
    src/service/justfloat_stream_parser.cpp
    src/service/motor_control_service.cpp
    src/service/session_service.cpp
    src/service/simulation_data_source.cpp
    src/ui/workspace_state.cpp
    src/ui/theme_manager.cpp
    src/ui/dashboard_panel.cpp
    src/ui/dashboard_canvas.cpp
    src/ui/waveform_channel_model.cpp
    src/ui/waveform_workspace.cpp
    src/ui/waveform_window.cpp
    src/ui/workbench/connection_panel.cpp
    src/ui/workbench/motor_control_panel.cpp
    src/ui/workbench/diagnostics_panel.cpp
    src/ui/workbench/logs_panel.cpp
    src/ui/workbench/settings_panel.cpp
    src/ui/widgets/gauge_widget.cpp
    src/ui/widgets/multi_channel_trend_widget.cpp
    src/ui/widgets/trend_widget.cpp
    src/ui/widgets/state_lamp_widget.cpp
    src/ui/main_window.cpp
)

add_executable(DriverStudio ${DRIVER_STUDIO_SOURCES})

target_include_directories(DriverStudio PRIVATE src)
target_link_libraries(DriverStudio PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)

enable_testing()

set(TEST_SOURCES
    tests/test_main.cpp
    src/core/bus_session_config.cpp
    src/core/bus_types.cpp
    src/core/canopen_codec.cpp
    src/core/modbus_rtu_codec.cpp
    src/transport/serial_rtu_transport.cpp
    src/transport/can_transport.cpp
    src/transport/ethercat_transport.cpp
    src/transport/simulated_transport.cpp
    src/protocol/modbus_rtu_adapter.cpp
    src/protocol/canopen_adapter.cpp
    src/protocol/ethercat_coe_adapter.cpp
    src/factory/transport_factory.cpp
    src/factory/protocol_adapter_factory.cpp
    src/motor/modbus_motor_protocol_profile.cpp
    src/service/justfloat_stream_parser.cpp
    src/service/motor_control_service.cpp
    src/service/session_service.cpp
    src/service/simulation_data_source.cpp
    src/ui/workspace_state.cpp
    src/ui/theme_manager.cpp
    src/ui/waveform_channel_model.cpp
    src/ui/waveform_workspace.cpp
    src/ui/waveform_window.cpp
    src/ui/workbench/connection_panel.cpp
    src/ui/workbench/motor_control_panel.cpp
    src/ui/workbench/diagnostics_panel.cpp
    src/ui/workbench/logs_panel.cpp
    src/ui/workbench/settings_panel.cpp
    src/ui/widgets/multi_channel_trend_widget.cpp
    src/ui/main_window.cpp
)

add_executable(DriverStudioTests ${TEST_SOURCES})
target_include_directories(DriverStudioTests PRIVATE src tests)
target_link_libraries(DriverStudioTests PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)

add_test(NAME phase_d_unit_tests COMMAND DriverStudioTests)

if (WIN32)
    set(TEST_RUNTIME_PATH
        "C:/Qt/6.11.0/mingw_64/bin;C:/Qt/Tools/mingw1310_64/bin;$ENV{PATH}")
    set_tests_properties(phase_d_unit_tests PROPERTIES
        ENVIRONMENT "PATH=${TEST_RUNTIME_PATH}")
endif ()

