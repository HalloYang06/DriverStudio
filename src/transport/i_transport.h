#pragma once

#include <optional>

#include <QString>

#include "core/bus_session_config.h"
#include "core/byte_buffer.h"

enum class LinkHealth {
    Online,
    Degraded,
    Offline
};

class ITransport {
public:
    virtual ~ITransport() = default;

    virtual bool open(const BusSessionConfig &config, QString *error = nullptr) = 0;
    virtual void close() = 0;
    virtual bool send(const ByteBuffer &data, QString *error = nullptr) = 0;
    virtual std::optional<ByteBuffer> receive(int timeoutMs, QString *error = nullptr) = 0;
    virtual LinkHealth health() const = 0;
};

