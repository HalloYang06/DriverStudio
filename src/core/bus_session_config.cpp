#include "core/bus_session_config.h"

namespace {

bool ensure(bool condition, const QString &message, QString *error)
{
    if (condition) {
        return true;
    }
    if (error != nullptr) {
        *error = message;
    }
    return false;
}

} // namespace

QJsonObject BusSessionConfig::toJson() const
{
    QJsonObject root;
    root["busType"] = busTypeToString(busType);
    root["nodeId"] = nodeId;
    root["requestTimeoutMs"] = requestTimeoutMs;
    root["retryCount"] = retryCount;
    root["autoReconnect"] = autoReconnect;

    QJsonObject rs485Obj;
    rs485Obj["portName"] = rs485.portName;
    rs485Obj["baudRate"] = rs485.baudRate;
    rs485Obj["parity"] = rs485.parity;
    rs485Obj["dataBits"] = rs485.dataBits;
    rs485Obj["stopBits"] = rs485.stopBits;
    root["rs485"] = rs485Obj;

    QJsonObject canObj;
    canObj["channel"] = can.channel;
    canObj["bitrate"] = can.bitrate;
    canObj["extendedId"] = can.extendedId;
    root["can"] = canObj;

    QJsonObject ethercatObj;
    ethercatObj["nicName"] = ethercat.nicName;
    ethercatObj["cycleTimeUs"] = ethercat.cycleTimeUs;
    ethercatObj["slaveFilter"] = ethercat.slaveFilter;
    root["ethercat"] = ethercatObj;

    return root;
}

std::optional<BusSessionConfig> BusSessionConfig::fromJson(const QJsonObject &obj, QString *error)
{
    BusSessionConfig config;

    auto busType = busTypeFromString(obj.value("busType").toString());
    if (!ensure(busType.has_value(), "busType 无效", error)) {
        return std::nullopt;
    }
    config.busType = *busType;

    config.nodeId = obj.value("nodeId").toInt(config.nodeId);
    config.requestTimeoutMs = obj.value("requestTimeoutMs").toInt(config.requestTimeoutMs);
    config.retryCount = obj.value("retryCount").toInt(config.retryCount);
    config.autoReconnect = obj.value("autoReconnect").toBool(config.autoReconnect);

    if (!ensure(config.nodeId > 0, "nodeId 必须大于 0", error)) {
        return std::nullopt;
    }
    if (!ensure(config.requestTimeoutMs > 0, "requestTimeoutMs 必须大于 0", error)) {
        return std::nullopt;
    }
    if (!ensure(config.retryCount >= 0, "retryCount 不能小于 0", error)) {
        return std::nullopt;
    }

    const QJsonObject rs485Obj = obj.value("rs485").toObject();
    if (!rs485Obj.isEmpty()) {
        config.rs485.portName = rs485Obj.value("portName").toString(config.rs485.portName);
        config.rs485.baudRate = rs485Obj.value("baudRate").toInt(config.rs485.baudRate);
        config.rs485.parity = rs485Obj.value("parity").toString(config.rs485.parity);
        config.rs485.dataBits = rs485Obj.value("dataBits").toInt(config.rs485.dataBits);
        config.rs485.stopBits = rs485Obj.value("stopBits").toInt(config.rs485.stopBits);
    }

    const QJsonObject canObj = obj.value("can").toObject();
    if (!canObj.isEmpty()) {
        config.can.channel = canObj.value("channel").toString(config.can.channel);
        config.can.bitrate = canObj.value("bitrate").toInt(config.can.bitrate);
        config.can.extendedId = canObj.value("extendedId").toBool(config.can.extendedId);
    }

    const QJsonObject ethercatObj = obj.value("ethercat").toObject();
    if (!ethercatObj.isEmpty()) {
        config.ethercat.nicName = ethercatObj.value("nicName").toString(config.ethercat.nicName);
        config.ethercat.cycleTimeUs = ethercatObj.value("cycleTimeUs").toInt(config.ethercat.cycleTimeUs);
        config.ethercat.slaveFilter = ethercatObj.value("slaveFilter").toString(config.ethercat.slaveFilter);
    }

    return config;
}

