#include "transport/ethercat_transport.h"

bool EthercatTransport::open(const BusSessionConfig &config, QString *error)
{
    if (config.busType != BusType::Ethercat) {
        if (error != nullptr) {
            *error = "EthercatTransport 仅支持 EtherCAT";
        }
        health_ = LinkHealth::Offline;
        return false;
    }

    if (error != nullptr) {
        *error = "EtherCAT 为 v2 规划功能，v1.1 不可用";
    }
    health_ = LinkHealth::Offline;
    return false;
}

void EthercatTransport::close()
{
    health_ = LinkHealth::Offline;
}

bool EthercatTransport::send(const ByteBuffer &, QString *error)
{
    if (error != nullptr) {
        *error = "EtherCAT 为 v2 规划功能，v1.1 不可用";
    }
    return false;
}

std::optional<ByteBuffer> EthercatTransport::receive(int, QString *error)
{
    if (error != nullptr) {
        *error = "EtherCAT 为 v2 规划功能，v1.1 不可用";
    }
    return std::nullopt;
}

LinkHealth EthercatTransport::health() const
{
    return health_;
}

