#include "service/session_service.h"

bool SessionService::start(const BusSessionConfig &config, bool simulationMode, QString *error)
{
    stop();

    config_ = config;
    transport_ = TransportFactory::create(config.busType, simulationMode);
    adapter_ = ProtocolAdapterFactory::create(config.busType);

    if (transport_ == nullptr || adapter_ == nullptr) {
        if (error != nullptr) {
            *error = "无法创建通信或协议对象";
        }
        return false;
    }

    if (!transport_->open(config, error)) {
        running_ = false;
        return false;
    }

    running_ = true;
    return true;
}

void SessionService::stop()
{
    if (transport_ != nullptr) {
        transport_->close();
    }
    transport_.reset();
    adapter_.reset();
    running_ = false;
}

bool SessionService::sendCommand(const Command &command, ProtocolResponse *response, QString *error)
{
    if (!running_ || transport_ == nullptr || adapter_ == nullptr) {
        if (error != nullptr) {
            *error = "会话未启动";
        }
        return false;
    }

    Command commandWithNode = command;
    commandWithNode.nodeId = command.nodeId == 0 ? static_cast<quint8>(config_.nodeId) : command.nodeId;

    const ByteBuffer request = adapter_->buildRequest(commandWithNode);
    if (request.isEmpty()) {
        if (error != nullptr) {
            *error = "命令构建失败，请检查功能码和参数";
        }
        return false;
    }
    if (!transport_->send(request, error)) {
        return false;
    }

    auto buffer = transport_->receive(config_.requestTimeoutMs, error);
    if (!buffer.has_value()) {
        return false;
    }

    const ProtocolResponse parsed = adapter_->parseResponse(*buffer);
    if (response != nullptr) {
        *response = parsed;
    }
    if (!parsed.success && error != nullptr && error->isEmpty()) {
        *error = parsed.errorMessage.isEmpty() ? "协议响应失败" : parsed.errorMessage;
    }
    return parsed.success;
}

bool SessionService::isRunning() const
{
    return running_;
}

LinkHealth SessionService::health() const
{
    if (transport_ == nullptr) {
        return LinkHealth::Offline;
    }
    return transport_->health();
}

