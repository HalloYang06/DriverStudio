#pragma once

#include <optional>

#include <QString>

enum class BusType {
    Rs485,
    Can,
    Ethercat
};

QString busTypeToString(BusType busType);
std::optional<BusType> busTypeFromString(const QString &value);

