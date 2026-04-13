#pragma once

#include <QtGlobal>

namespace ModbusMotorRegisterMap {
constexpr quint16 kEnable = 0x0202;
constexpr quint16 kStartMotion = 0x0203;
constexpr quint16 kSetZero = 0x0204;
constexpr quint16 kClearFault = 0x0205;
constexpr quint16 kTargetPosition = 0x0301;
constexpr quint16 kTargetSpeed = 0x0303;
constexpr quint16 kTargetCurrent = 0x0305;
constexpr quint16 kAcceleration = 0x0307;
constexpr quint16 kDeceleration = 0x0309;
constexpr quint16 kRunTimeMs = 0x030B;
constexpr quint16 kPositionFeedback = 0x0101;
constexpr quint16 kSpeedFeedback = 0x0103;
constexpr quint16 kCurrentFeedback = 0x0105;
constexpr quint16 kControlMode = 0x0321;
constexpr quint16 kMoving = 0x0322;
constexpr quint16 kFaultFlag = 0x0001;
constexpr quint16 kCurrentLoopKp = 0x0401;
constexpr quint16 kCurrentLoopKi = 0x0403;
constexpr quint16 kCurrentLoopKf = 0x0405;
constexpr quint16 kSpeedLoopKp = 0x0411;
constexpr quint16 kSpeedLoopKi = 0x0413;
constexpr quint16 kSpeedLoopKf = 0x0415;
constexpr quint16 kPositionLoopKp = 0x0421;
constexpr quint16 kPositionLoopVelocityFeedforward = 0x0423;
constexpr quint16 kPositionLoopAccelerationFeedforward = 0x0425;
} // namespace ModbusMotorRegisterMap
