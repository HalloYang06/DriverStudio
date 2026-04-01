#include "transport/simulated_transport.h"

#include <QThread>

bool SimulatedTransport::open(const BusSessionConfig &config, QString *)
{
    config_ = config;
    opened_ = true;
    return true;
}

void SimulatedTransport::close()
{
    opened_ = false;
    while (!rxQueue_.empty()) {
        rxQueue_.pop();
    }
}

bool SimulatedTransport::send(const ByteBuffer &data, QString *error)
{
    if (!opened_) {
        if (error != nullptr) {
            *error = "仿真链路未打开";
        }
        return false;
    }

    ByteBuffer ack = "SIM_ACK:";
    ack.append(busTypeToString(config_.busType).toUtf8());
    ack.append(":");
    ack.append(data.toHex());
    rxQueue_.push(ack);
    return true;
}

std::optional<ByteBuffer> SimulatedTransport::receive(int timeoutMs, QString *error)
{
    if (!opened_) {
        if (error != nullptr) {
            *error = "仿真链路未打开";
        }
        return std::nullopt;
    }

    const int sleepMs = timeoutMs <= 0 ? 0 : qMin(timeoutMs, 5);
    if (sleepMs > 0) {
        QThread::msleep(static_cast<unsigned long>(sleepMs));
    }

    if (rxQueue_.empty()) {
        if (error != nullptr) {
            *error = "仿真链路接收超时";
        }
        return std::nullopt;
    }

    ByteBuffer data = rxQueue_.front();
    rxQueue_.pop();
    return data;
}

LinkHealth SimulatedTransport::health() const
{
    return opened_ ? LinkHealth::Online : LinkHealth::Offline;
}

int SimulatedTransport::pendingFrameCount() const
{
    return static_cast<int>(rxQueue_.size());
}

