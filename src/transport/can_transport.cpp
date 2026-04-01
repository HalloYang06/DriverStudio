#include "transport/can_transport.h"

bool CanTransport::open(const BusSessionConfig &config, QString *error)
{
    if (config.busType != BusType::Can) {
        if (error != nullptr) {
            *error = "CanTransport 仅支持 CAN";
        }
        health_ = LinkHealth::Offline;
        return false;
    }

    if (error != nullptr) {
        *error = "Phase C 才会接入真实 CAN 链路";
    }
    health_ = LinkHealth::Degraded;
    return false;
}

void CanTransport::close()
{
    health_ = LinkHealth::Offline;
}

bool CanTransport::send(const ByteBuffer &, QString *error)
{
    if (error != nullptr) {
        *error = "CanTransport 尚未实现发送";
    }
    return false;
}

std::optional<ByteBuffer> CanTransport::receive(int, QString *error)
{
    if (error != nullptr) {
        *error = "CanTransport 尚未实现接收";
    }
    return std::nullopt;
}

LinkHealth CanTransport::health() const
{
    return health_;
}

