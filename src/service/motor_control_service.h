#pragma once

#include <memory>

#include <QMap>
#include <QString>

#include "motor/motor_protocol_profile.h"

class SessionService;

class MotorControlService {
public:
    explicit MotorControlService(SessionService *session);

    MotorCapabilities capabilities() const;
    bool applyQuickAction(MotorQuickAction action, QString *error = nullptr);
    bool startMotion(const MotorMotionCommand &motion, QString *error = nullptr);
    bool stopMotion(QString *error = nullptr);
    bool refreshTelemetry(MotorTelemetry *telemetry, QString *error = nullptr);
    bool readTuning(ThreeLoopTuning *tuning, QString *error = nullptr);
    bool applyTuning(const ThreeLoopTuning &tuning, QString *error = nullptr);

private:
    bool executeBatch(const QVector<Command> &commands, QString *error);
    bool ensureReady(QString *error) const;
    quint8 activeNodeId() const;

    SessionService *session_{nullptr};
    mutable QMap<quint16, quint16> registerCache_{};
    std::unique_ptr<MotorProtocolProfile> modbusProfile_{};
};
