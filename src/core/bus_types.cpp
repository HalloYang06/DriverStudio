#include "core/bus_types.h"

QString busTypeToString(BusType busType)
{
    switch (busType) {
    case BusType::Rs485:
        return "RS485";
    case BusType::Can:
        return "CAN";
    case BusType::Ethercat:
        return "EtherCAT";
    }
    return "Unknown";
}

std::optional<BusType> busTypeFromString(const QString &value)
{
    const QString normalized = value.trimmed().toUpper();
    if (normalized == "RS485") {
        return BusType::Rs485;
    }
    if (normalized == "CAN") {
        return BusType::Can;
    }
    if (normalized == "ETHERCAT") {
        return BusType::Ethercat;
    }
    return std::nullopt;
}

