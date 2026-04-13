#pragma once

#include "motor/motor_protocol_profile.h"

class ModbusMotorProtocolProfile : public MotorProtocolProfile {
public:
    MotorCapabilities capabilities() const override;
    QVector<Command> buildQuickAction(MotorQuickAction action, quint8 nodeId) const override;
    QVector<Command> buildStartMotion(const MotorMotionCommand &motion, quint8 nodeId) const override;
    QVector<Command> buildStopMotion(quint8 nodeId) const override;
    QVector<Command> buildReadTelemetry(quint8 nodeId) const override;
    QVector<Command> buildReadTuning(quint8 nodeId) const override;
    QVector<Command> buildWriteTuning(const ThreeLoopTuning &tuning, quint8 nodeId) const override;
    MotorTelemetry decodeTelemetry(const QMap<quint16, quint16> &cache) const override;
    ThreeLoopTuning decodeTuning(const QMap<quint16, quint16> &cache) const override;
};
