#include "transport/serial_rtu_transport.h"

bool SerialRtuTransport::open(const BusSessionConfig &config, QString *error)
{
    if (config.busType != BusType::Rs485) {
        if (error != nullptr) {
            *error = "SerialRtuTransport 仅支持 RS485";
        }
        health_ = LinkHealth::Offline;
        return false;
    }

    if (error != nullptr) {
        *error = "Phase B 才会接入真实串口链路";
    }
    health_ = LinkHealth::Degraded;
    return false;
}

void SerialRtuTransport::close()
{
    health_ = LinkHealth::Offline;
}

bool SerialRtuTransport::send(const ByteBuffer &, QString *error)
{
    if (error != nullptr) {
        *error = "SerialRtuTransport 尚未实现发送";
    }
    return false;
}

std::optional<ByteBuffer> SerialRtuTransport::receive(int, QString *error)
{
    if (error != nullptr) {
        *error = "SerialRtuTransport 尚未实现接收";
    }
    return std::nullopt;
}

LinkHealth SerialRtuTransport::health() const
{
    return health_;
}

