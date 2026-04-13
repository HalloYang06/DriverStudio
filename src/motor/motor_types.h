#pragma once

enum class MotorControlMode {
    Position = 0,
    Speed = 1,
    Current = 2,
};

enum class MotorQuickAction {
    Enable,
    Disable,
    StopMotion,
    ClearFault,
    SetZero,
};

struct MotorCapabilities {
    bool supportsMotion{true};
    bool supportsThreeLoopTuning{true};
    bool supportsSetZero{true};
    bool supportsClearFault{true};
    bool supportsJustFloatWaveform{true};
};

struct MotorTelemetry {
    bool connected{false};
    bool enabled{false};
    bool moving{false};
    bool faultActive{false};
    MotorControlMode mode{MotorControlMode::Position};
    double positionDeg{0.0};
    double speedRpm{0.0};
    double currentA{0.0};
};

struct MotorMotionCommand {
    MotorControlMode mode{MotorControlMode::Position};
    double targetPositionDeg{0.0};
    double targetSpeedRpm{0.0};
    double targetCurrentA{0.0};
    double acceleration{0.0};
    double deceleration{0.0};
    double runTimeMs{0.0};
};

struct ThreeLoopTuning {
    double currentKp{0.0};
    double currentKi{0.0};
    double currentKf{0.0};
    double speedKp{0.0};
    double speedKi{0.0};
    double speedKf{0.0};
    double positionKp{0.0};
    double positionVelocityFeedforward{0.0};
    double positionAccelerationFeedforward{0.0};
};
