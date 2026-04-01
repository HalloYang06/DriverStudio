#include "transport/simulated_transport.h"

#include <QThread>

#include "core/modbus_rtu_codec.h"

namespace {

quint16 toWord(const ByteBuffer &buffer, int offset)
{
    return static_cast<quint16>((static_cast<quint8>(buffer.at(offset)) << 8)
                                | static_cast<quint8>(buffer.at(offset + 1)));
}

} // namespace

bool SimulatedTransport::open(const BusSessionConfig &config, QString *)
{
    config_ = config;
    opened_ = true;
    initRegisters();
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

    if (config_.busType == BusType::Rs485) {
        const ByteBuffer response = handleRs485Request(data, error);
        if (response.isEmpty()) {
            return false;
        }
        rxQueue_.push(response);
        return true;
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

ByteBuffer SimulatedTransport::handleRs485Request(const ByteBuffer &request, QString *error)
{
    if (request.size() < 8 || !modbusHasValidCrc(request)) {
        if (error != nullptr) {
            *error = "Modbus RTU 请求帧非法或 CRC 错误";
        }
        return {};
    }

    const quint8 nodeId = static_cast<quint8>(request.at(0));
    const quint8 functionCode = static_cast<quint8>(request.at(1));

    if (functionCode == 0x03) {
        const quint16 start = toWord(request, 2);
        const quint16 quantity = toWord(request, 4);
        if (quantity == 0 || quantity > 0x7D) {
            return buildExceptionFrame(nodeId, functionCode, 0x03);
        }

        ByteBuffer response;
        response.append(static_cast<char>(nodeId));
        response.append(static_cast<char>(functionCode));
        response.append(static_cast<char>((quantity * 2) & 0xFF));
        for (quint16 i = 0; i < quantity; ++i) {
            const quint16 value = holdingRegisters_.value(static_cast<quint16>(start + i), 0);
            response.append(static_cast<char>((value >> 8) & 0xFF));
            response.append(static_cast<char>(value & 0xFF));
        }
        modbusAppendCrc(&response);
        return response;
    }

    if (functionCode == 0x06) {
        const quint16 address = toWord(request, 2);
        const quint16 value = toWord(request, 4);
        holdingRegisters_.insert(address, value);

        ByteBuffer response = request.left(6);
        modbusAppendCrc(&response);
        return response;
    }

    if (functionCode == 0x10) {
        const quint16 start = toWord(request, 2);
        const quint16 quantity = toWord(request, 4);
        const quint8 byteCount = static_cast<quint8>(request.at(6));

        if (quantity == 0 || byteCount != quantity * 2 || request.size() != 9 + byteCount) {
            return buildExceptionFrame(nodeId, functionCode, 0x03);
        }

        for (quint16 i = 0; i < quantity; ++i) {
            const int offset = 7 + i * 2;
            const quint16 value = toWord(request, offset);
            holdingRegisters_.insert(static_cast<quint16>(start + i), value);
        }

        ByteBuffer response;
        response.append(static_cast<char>(nodeId));
        response.append(static_cast<char>(functionCode));
        response.append(static_cast<char>((start >> 8) & 0xFF));
        response.append(static_cast<char>(start & 0xFF));
        response.append(static_cast<char>((quantity >> 8) & 0xFF));
        response.append(static_cast<char>(quantity & 0xFF));
        modbusAppendCrc(&response);
        return response;
    }

    return buildExceptionFrame(nodeId, functionCode, 0x01);
}

ByteBuffer SimulatedTransport::buildExceptionFrame(quint8 nodeId, quint8 functionCode, quint8 exceptionCode) const
{
    ByteBuffer response;
    response.append(static_cast<char>(nodeId));
    response.append(static_cast<char>(functionCode | 0x80));
    response.append(static_cast<char>(exceptionCode));
    modbusAppendCrc(&response);
    return response;
}

void SimulatedTransport::initRegisters()
{
    holdingRegisters_.clear();
    holdingRegisters_.insert(0x2000, 1200);
    holdingRegisters_.insert(0x2001, 45);
    holdingRegisters_.insert(0x2002, 16);
    holdingRegisters_.insert(0x2003, 0);
}
