#pragma once

#include <functional>
#include <memory>
#include <optional>

#include <QString>

#include "core/bus_session_config.h"
#include "core/protocol_types.h"
#include "factory/protocol_adapter_factory.h"
#include "factory/transport_factory.h"

class SessionService {
public:
    using RawFrameObserver = std::function<void(const QString &direction, const ByteBuffer &payload, const QString &message)>;

    bool start(const BusSessionConfig &config, bool simulationMode, QString *error = nullptr);
    void stop();

    bool sendCommand(const Command &command, ProtocolResponse *response, QString *error = nullptr);
    void setRawFrameObserver(RawFrameObserver observer);

    bool isRunning() const;
    LinkHealth health() const;
    std::optional<BusSessionConfig> currentConfig() const;

private:
    BusSessionConfig config_{};
    bool running_{false};
    std::unique_ptr<ITransport> transport_{};
    std::unique_ptr<IProtocolAdapter> adapter_{};
    RawFrameObserver rawFrameObserver_{};
};

