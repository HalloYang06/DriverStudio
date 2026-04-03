#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "transport/i_transport.h"

class SerialRtuTransport : public ITransport {
public:
    bool open(const BusSessionConfig &config, QString *error = nullptr) override;
    void close() override;
    bool send(const ByteBuffer &data, QString *error = nullptr) override;
    std::optional<ByteBuffer> receive(int timeoutMs, QString *error = nullptr) override;
    LinkHealth health() const override;

private:
    LinkHealth health_{LinkHealth::Offline};
    BusSessionConfig config_{};
#ifdef _WIN32
    HANDLE portHandle_{INVALID_HANDLE_VALUE};
#endif
};
