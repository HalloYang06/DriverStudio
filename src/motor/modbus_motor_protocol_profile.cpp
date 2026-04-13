#include "motor/modbus_motor_protocol_profile.h"

#include <array>
#include <cstring>

#include "motor/modbus_motor_register_map.h"

namespace {

Command writeSingle(quint16 address, quint16 value, quint8 nodeId)
{
    Command command;
    command.nodeId = nodeId;
    command.commandCode = 0x06;
    command.index = address;
    command.words = {value};
    return command;
}

Command writeFloat(quint16 address, double value, quint8 nodeId)
{
    float asFloat = static_cast<float>(value);
    quint32 raw = 0;
    std::memcpy(&raw, &asFloat, sizeof(raw));

    Command command;
    command.nodeId = nodeId;
    command.commandCode = 0x10;
    command.index = address;
    command.words = {
        static_cast<quint16>((raw >> 16) & 0xFFFFU),
        static_cast<quint16>(raw & 0xFFFFU),
    };
    return command;
}

Command readHolding(quint16 address, quint16 count, quint8 nodeId)
{
    Command command;
    command.nodeId = nodeId;
    command.commandCode = 0x03;
    command.index = address;
    command.words = {count};
    return command;
}

Command readInput(quint16 address, quint16 count, quint8 nodeId)
{
    Command command;
    command.nodeId = nodeId;
    command.commandCode = 0x04;
    command.index = address;
    command.words = {count};
    return command;
}

double readFloat(const QMap<quint16, quint16> &cache, quint16 address)
{
    const quint32 raw = (static_cast<quint32>(cache.value(address, 0)) << 16)
                        | static_cast<quint32>(cache.value(static_cast<quint16>(address + 1), 0));
    float value = 0.0F;
    std::memcpy(&value, &raw, sizeof(value));
    return value;
}

MotorControlMode readMode(const QMap<quint16, quint16> &cache)
{
    switch (cache.value(ModbusMotorRegisterMap::kControlMode, 0)) {
    case 1:
        return MotorControlMode::Speed;
    case 2:
        return MotorControlMode::Current;
    default:
        return MotorControlMode::Position;
    }
}

} // namespace

MotorCapabilities ModbusMotorProtocolProfile::capabilities() const
{
    return {};
}

QVector<Command> ModbusMotorProtocolProfile::buildQuickAction(MotorQuickAction action, quint8 nodeId) const
{
    using namespace ModbusMotorRegisterMap;

    switch (action) {
    case MotorQuickAction::Enable:
        return {writeSingle(kEnable, 1, nodeId)};
    case MotorQuickAction::Disable:
        return {writeSingle(kEnable, 0, nodeId)};
    case MotorQuickAction::StopMotion:
        return buildStopMotion(nodeId);
    case MotorQuickAction::ClearFault:
        return {writeSingle(kClearFault, 1, nodeId)};
    case MotorQuickAction::SetZero:
        return {writeSingle(kSetZero, 1, nodeId)};
    }
    return {};
}

QVector<Command> ModbusMotorProtocolProfile::buildStartMotion(const MotorMotionCommand &motion, quint8 nodeId) const
{
    using namespace ModbusMotorRegisterMap;

    return {
        writeFloat(kTargetPosition, motion.targetPositionDeg, nodeId),
        writeFloat(kTargetSpeed, motion.targetSpeedRpm, nodeId),
        writeFloat(kTargetCurrent, motion.targetCurrentA, nodeId),
        writeFloat(kAcceleration, motion.acceleration, nodeId),
        writeFloat(kDeceleration, motion.deceleration, nodeId),
        writeSingle(kStartMotion, 1, nodeId),
    };
}

QVector<Command> ModbusMotorProtocolProfile::buildStopMotion(quint8 nodeId) const
{
    return {writeSingle(ModbusMotorRegisterMap::kStartMotion, 0, nodeId)};
}

QVector<Command> ModbusMotorProtocolProfile::buildReadTelemetry(quint8 nodeId) const
{
    using namespace ModbusMotorRegisterMap;

    return {
        readInput(kPositionFeedback, 6, nodeId),
        readHolding(kEnable, 1, nodeId),
        readHolding(kControlMode, 2, nodeId),
        readHolding(kFaultFlag, 1, nodeId),
    };
}

QVector<Command> ModbusMotorProtocolProfile::buildReadTuning(quint8 nodeId) const
{
    using namespace ModbusMotorRegisterMap;

    const quint16 count = static_cast<quint16>(kPositionLoopAccelerationFeedforward + 2 - kCurrentLoopKp);
    return {readHolding(kCurrentLoopKp, count, nodeId)};
}

QVector<Command> ModbusMotorProtocolProfile::buildWriteTuning(const ThreeLoopTuning &tuning, quint8 nodeId) const
{
    using namespace ModbusMotorRegisterMap;

    return {
        writeFloat(kCurrentLoopKp, tuning.currentKp, nodeId),
        writeFloat(kCurrentLoopKi, tuning.currentKi, nodeId),
        writeFloat(kCurrentLoopKf, tuning.currentKf, nodeId),
        writeFloat(kSpeedLoopKp, tuning.speedKp, nodeId),
        writeFloat(kSpeedLoopKi, tuning.speedKi, nodeId),
        writeFloat(kSpeedLoopKf, tuning.speedKf, nodeId),
        writeFloat(kPositionLoopKp, tuning.positionKp, nodeId),
        writeFloat(kPositionLoopVelocityFeedforward, tuning.positionVelocityFeedforward, nodeId),
        writeFloat(kPositionLoopAccelerationFeedforward, tuning.positionAccelerationFeedforward, nodeId),
    };
}

MotorTelemetry ModbusMotorProtocolProfile::decodeTelemetry(const QMap<quint16, quint16> &cache) const
{
    using namespace ModbusMotorRegisterMap;

    MotorTelemetry telemetry;
    telemetry.connected = true;
    telemetry.enabled = cache.value(kEnable, 0) != 0;
    telemetry.moving = cache.value(kMoving, 0) != 0;
    telemetry.faultActive = cache.value(kFaultFlag, 0) != 0;
    telemetry.mode = readMode(cache);
    telemetry.positionDeg = readFloat(cache, kPositionFeedback);
    telemetry.speedRpm = readFloat(cache, kSpeedFeedback);
    telemetry.currentA = readFloat(cache, kCurrentFeedback);
    return telemetry;
}

ThreeLoopTuning ModbusMotorProtocolProfile::decodeTuning(const QMap<quint16, quint16> &cache) const
{
    using namespace ModbusMotorRegisterMap;

    ThreeLoopTuning tuning;
    tuning.currentKp = readFloat(cache, kCurrentLoopKp);
    tuning.currentKi = readFloat(cache, kCurrentLoopKi);
    tuning.currentKf = readFloat(cache, kCurrentLoopKf);
    tuning.speedKp = readFloat(cache, kSpeedLoopKp);
    tuning.speedKi = readFloat(cache, kSpeedLoopKi);
    tuning.speedKf = readFloat(cache, kSpeedLoopKf);
    tuning.positionKp = readFloat(cache, kPositionLoopKp);
    tuning.positionVelocityFeedforward = readFloat(cache, kPositionLoopVelocityFeedforward);
    tuning.positionAccelerationFeedforward = readFloat(cache, kPositionLoopAccelerationFeedforward);
    return tuning;
}
