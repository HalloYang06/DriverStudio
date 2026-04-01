#pragma once

#include <QHash>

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
    ByteBuffer handleRs485Request(const ByteBuffer &request, QString *error);
    ByteBuffer buildExceptionFrame(quint8 nodeId, quint8 functionCode, quint8 exceptionCode) const;
    void initRegisters();

    bool opened_{false};
    BusSessionConfig config_{};
    QHash<quint16, quint16> holdingRegisters_{};
    std::queue<ByteBuffer> rxQueue_{};
};
