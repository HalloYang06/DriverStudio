#include "service/motor_control_service.h"

#include "core/bus_types.h"
#include "motor/modbus_motor_protocol_profile.h"
#include "service/session_service.h"

namespace {

void setError(QString *error, const QString &message)
{
    if (error != nullptr) {
        *error = message;
    }
}

} // namespace

MotorControlService::MotorControlService(SessionService *session)
    : session_(session)
    , modbusProfile_(std::make_unique<ModbusMotorProtocolProfile>())
{
}

MotorCapabilities MotorControlService::capabilities() const
{
    return modbusProfile_->capabilities();
}

bool MotorControlService::applyQuickAction(MotorQuickAction action, QString *error)
{
    if (!ensureReady(error)) {
        return false;
    }
    return executeBatch(modbusProfile_->buildQuickAction(action, activeNodeId()), error);
}

bool MotorControlService::startMotion(const MotorMotionCommand &motion, QString *error)
{
    if (!ensureReady(error)) {
        return false;
    }
    return executeBatch(modbusProfile_->buildStartMotion(motion, activeNodeId()), error);
}

bool MotorControlService::stopMotion(QString *error)
{
    if (!ensureReady(error)) {
        return false;
    }
    return executeBatch(modbusProfile_->buildStopMotion(activeNodeId()), error);
}

bool MotorControlService::refreshTelemetry(MotorTelemetry *telemetry, QString *error)
{
    if (telemetry == nullptr) {
        setError(error, "Motor telemetry output is null");
        return false;
    }
    if (!ensureReady(error)) {
        return false;
    }
    if (!executeBatch(modbusProfile_->buildReadTelemetry(activeNodeId()), error)) {
        return false;
    }
    *telemetry = modbusProfile_->decodeTelemetry(registerCache_);
    return true;
}

bool MotorControlService::readTuning(ThreeLoopTuning *tuning, QString *error)
{
    if (tuning == nullptr) {
        setError(error, "Motor tuning output is null");
        return false;
    }
    if (!ensureReady(error)) {
        return false;
    }
    if (!executeBatch(modbusProfile_->buildReadTuning(activeNodeId()), error)) {
        return false;
    }
    *tuning = modbusProfile_->decodeTuning(registerCache_);
    return true;
}

bool MotorControlService::applyTuning(const ThreeLoopTuning &tuning, QString *error)
{
    if (!ensureReady(error)) {
        return false;
    }
    return executeBatch(modbusProfile_->buildWriteTuning(tuning, activeNodeId()), error);
}

bool MotorControlService::executeBatch(const QVector<Command> &commands, QString *error)
{
    for (const Command &command : commands) {
        ProtocolResponse response;
        if (!session_->sendCommand(command, &response, error)) {
            return false;
        }

        if (command.commandCode == 0x03 || command.commandCode == 0x04) {
            for (int i = 0; i < response.words.size(); ++i) {
                registerCache_.insert(static_cast<quint16>(command.index + i), response.words.at(i));
            }
        } else if (command.commandCode == 0x06 && !command.words.isEmpty()) {
            registerCache_.insert(command.index, command.words.first());
        } else if (command.commandCode == 0x10) {
            for (int i = 0; i < command.words.size(); ++i) {
                registerCache_.insert(static_cast<quint16>(command.index + i), command.words.at(i));
            }
        }
    }
    return true;
}

bool MotorControlService::ensureReady(QString *error) const
{
    if (session_ == nullptr || !session_->isRunning()) {
        setError(error, "Motor control requires an active session");
        return false;
    }

    const auto config = session_->currentConfig();
    if (!config.has_value()) {
        setError(error, "Motor control requires an active session config");
        return false;
    }

    if (config->busType != BusType::Rs485) {
        setError(error, "Motor control profile currently supports Modbus/RS485 sessions");
        return false;
    }

    return true;
}

quint8 MotorControlService::activeNodeId() const
{
    const auto config = session_ == nullptr ? std::optional<BusSessionConfig>{} : session_->currentConfig();
    return config.has_value() ? static_cast<quint8>(config->nodeId) : 1;
}
