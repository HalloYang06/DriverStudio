#include "service/session_service.h"

#include <algorithm>
#include <utility>

bool SessionService::start(const BusSessionConfig &config, bool simulationMode, QString *error)
{
    stop();

    config_ = config;
    transport_ = TransportFactory::create(config.busType, simulationMode);
    adapter_ = ProtocolAdapterFactory::create(config.busType);

    if (transport_ == nullptr || adapter_ == nullptr) {
        if (error != nullptr) {
            *error = "�޷�����ͨ�Ż�Э�����";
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
            *error = "�Ựδ����";
        }
        return false;
    }

    Command commandWithNode = command;
    commandWithNode.nodeId = command.nodeId == 0 ? static_cast<quint8>(config_.nodeId) : command.nodeId;

    const ByteBuffer request = adapter_->buildRequest(commandWithNode);
    if (request.isEmpty()) {
        if (error != nullptr) {
            *error = "�����ʧ�ܣ����鹦����Ͳ���";
        }
        if (rawFrameObserver_) {
            rawFrameObserver_("ERROR", {}, "�����ʧ��");
        }
        return false;
    }
    if (rawFrameObserver_) {
        rawFrameObserver_("TX", request, {});
    }

    const int totalAttempts = std::max(1, config_.retryCount + 1);
    QString lastError;

    for (int attempt = 1; attempt <= totalAttempts; ++attempt) {
        QString attemptError;
        if (!transport_->send(request, &attemptError)) {
            lastError = attemptError.isEmpty() ? "����ʧ��" : attemptError;
            if (rawFrameObserver_) {
                rawFrameObserver_("ERROR", {}, QString("��%1/%2�η���ʧ��: %3").arg(attempt).arg(totalAttempts).arg(lastError));
            }
            continue;
        }

        auto buffer = transport_->receive(config_.requestTimeoutMs, &attemptError);
        if (!buffer.has_value()) {
            lastError = attemptError.isEmpty() ? "����ʧ��" : attemptError;
            if (rawFrameObserver_) {
                rawFrameObserver_("ERROR", {}, QString("��%1/%2�ν���ʧ��: %3").arg(attempt).arg(totalAttempts).arg(lastError));
            }
            continue;
        }
        if (rawFrameObserver_) {
            rawFrameObserver_("RX", *buffer, {});
        }

        const ProtocolResponse parsed = adapter_->parseResponse(*buffer);
        if (response != nullptr) {
            *response = parsed;
        }
        if (parsed.success) {
            return true;
        }

        lastError = parsed.errorMessage.isEmpty() ? "Э����Ӧʧ��" : parsed.errorMessage;
        if (rawFrameObserver_) {
            rawFrameObserver_("ERROR", {}, QString("��%1/%2�ν���ʧ��: %3").arg(attempt).arg(totalAttempts).arg(lastError));
        }
    }

    if (error != nullptr) {
        *error = lastError.isEmpty() ? "Э����Ӧʧ��" : lastError;
    }
    return false;
}

void SessionService::setRawFrameObserver(RawFrameObserver observer)
{
    rawFrameObserver_ = std::move(observer);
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

std::optional<BusSessionConfig> SessionService::currentConfig() const
{
    if (!running_) {
        return std::nullopt;
    }
    return config_;
}
