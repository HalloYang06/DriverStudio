#pragma once

#include <QMap>
#include <QVector>

#include "core/protocol_types.h"
#include "motor/motor_types.h"

class MotorProtocolProfile {
public:
    virtual ~MotorProtocolProfile() = default;

    virtual MotorCapabilities capabilities() const = 0;
    virtual QVector<Command> buildQuickAction(MotorQuickAction action, quint8 nodeId) const = 0;
    virtual QVector<Command> buildStartMotion(const MotorMotionCommand &motion, quint8 nodeId) const = 0;
    virtual QVector<Command> buildStopMotion(quint8 nodeId) const = 0;
    virtual QVector<Command> buildReadTelemetry(quint8 nodeId) const = 0;
    virtual QVector<Command> buildReadTuning(quint8 nodeId) const = 0;
    virtual QVector<Command> buildWriteTuning(const ThreeLoopTuning &tuning, quint8 nodeId) const = 0;
    virtual MotorTelemetry decodeTelemetry(const QMap<quint16, quint16> &cache) const = 0;
    virtual ThreeLoopTuning decodeTuning(const QMap<quint16, quint16> &cache) const = 0;
};
