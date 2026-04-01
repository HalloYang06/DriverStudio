#pragma once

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
};

