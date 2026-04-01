#pragma once

#include <queue>

#include "transport/i_transport.h"

class SimulatedTransport : public ITransport {
public:
    bool open(const BusSessionConfig &config, QString *error = nullptr) override;
    void close() override;
    bool send(const ByteBuffer &data, QString *error = nullptr) override;
    std::optional<ByteBuffer> receive(int timeoutMs, QString *error = nullptr) override;
    LinkHealth health() const override;

    int pendingFrameCount() const;

private:
    bool opened_{false};
    BusSessionConfig config_{};
    std::queue<ByteBuffer> rxQueue_{};
};

