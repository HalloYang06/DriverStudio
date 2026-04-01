#pragma once

#include <optional>

#include <QJsonObject>
#include <QString>

#include "core/bus_types.h"

struct Rs485Config {
    QString portName{"COM1"};
    int baudRate{115200};
    QString parity{"N"};
    int dataBits{8};
    int stopBits{1};
};

struct CanConfig {
    QString channel{"can0"};
    int bitrate{500000};
    bool extendedId{false};
};

struct EthercatConfig {
    QString nicName{"eth0"};
    int cycleTimeUs{1000};
    QString slaveFilter{"*"};
};

struct BusSessionConfig {
    BusType busType{BusType::Rs485};
    int nodeId{1};
    int requestTimeoutMs{200};
    int retryCount{2};
    bool autoReconnect{true};

    Rs485Config rs485{};
    CanConfig can{};
    EthercatConfig ethercat{};

    QJsonObject toJson() const;
    static std::optional<BusSessionConfig> fromJson(const QJsonObject &obj, QString *error = nullptr);
};

