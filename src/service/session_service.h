#pragma once

#include <memory>

#include <QString>

#include "core/bus_session_config.h"
#include "core/protocol_types.h"
#include "factory/protocol_adapter_factory.h"
#include "factory/transport_factory.h"

class SessionService {
public:
    bool start(const BusSessionConfig &config, bool simulationMode, QString *error = nullptr);
    void stop();

    bool sendCommand(const Command &command, ProtocolResponse *response, QString *error = nullptr);

    bool isRunning() const;
    LinkHealth health() const;

private:
    BusSessionConfig config_{};
    bool running_{false};
    std::unique_ptr<ITransport> transport_{};
    std::unique_ptr<IProtocolAdapter> adapter_{};
};

