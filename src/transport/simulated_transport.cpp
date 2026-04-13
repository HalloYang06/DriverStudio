#include "transport/simulated_transport.h"

#include <QThread>

#include "core/canopen_codec.h"
#include "core/modbus_rtu_codec.h"
#include "motor/modbus_motor_register_map.h"

namespace {

constexpr quint8 kCanopenReqMagic = 0xCA;
constexpr quint8 kCanopenRspMagic = 0xCB;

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
    initCanObjects();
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

    if (config_.busType == BusType::Can) {
        const ByteBuffer response = handleCanRequest(data, error);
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

    if (functionCode == 0x03 || functionCode == 0x04) {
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
            const quint16 address = static_cast<quint16>(start + i);
            const quint16 value = functionCode == 0x03 ? holdingRegisters_.value(address, 0) : inputRegisters_.value(address, 0);
            response.append(static_cast<char>((value >> 8) & 0xFF));
            response.append(static_cast<char>(value & 0xFF));
        }
        modbusAppendCrc(&response);
        return response;
    }

    if (functionCode == 0x06) {
        const quint16 address = toWord(request, 2);
        const quint16 value = toWord(request, 4);
        writeHoldingRegister(address, value);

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
            writeHoldingRegister(static_cast<quint16>(start + i), value);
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

ByteBuffer SimulatedTransport::handleCanRequest(const ByteBuffer &request, QString *error)
{
    CanopenWireFrame req;
    QString parseError;
    if (!parseCanopenFrame(request, kCanopenReqMagic, &req, &parseError)) {
        if (error != nullptr) {
            *error = parseError;
        }
        return {};
    }

    CanopenWireFrame rsp;
    rsp.nodeId = req.nodeId;
    rsp.commandCode = req.commandCode;
    rsp.index = req.index;

    switch (req.commandCode) {
    case 0x01: {
        if (req.words.isEmpty()) {
            rsp.status = 0x14;
            break;
        }
        canNodeState_ = static_cast<quint8>(req.words.first() & 0xFF);
        rsp.words = {canNodeState_};
        break;
    }
    case 0x40: {
        const quint8 sub = req.words.isEmpty() ? 0 : static_cast<quint8>(req.words.first() & 0xFF);
        const quint32 key = canObjectKey(req.index, sub);
        if (!canObjectDictionary_.contains(key)) {
            rsp.status = 0x10;
            break;
        }
        rsp.words = {sub, canObjectDictionary_.value(key)};
        break;
    }
    case 0x23: {
        if (req.words.size() < 2) {
            rsp.status = 0x14;
            break;
        }
        const quint8 sub = static_cast<quint8>(req.words.at(0) & 0xFF);
        const quint16 value = req.words.at(1);
        canObjectDictionary_.insert(canObjectKey(req.index, sub), value);
        rsp.words = {sub, value};
        break;
    }
    case 0x20: {
        if (req.words.isEmpty()) {
            rsp.status = 0x14;
            break;
        }
        const quint16 target = req.words.first();
        canObjectDictionary_.insert(canObjectKey(0x2000, 0), target);
        canObjectDictionary_.insert(canObjectKey(0x60FF, 0), target);
        rsp.words = {target};
        break;
    }
    case 0x1A: {
        ++canPdoTick_;
        const quint16 baseSpeed = canObjectDictionary_.value(canObjectKey(0x2000, 0), 1200);
        const quint16 speed = static_cast<quint16>(baseSpeed + (canPdoTick_ % 40));
        const quint16 position = static_cast<quint16>((canPdoTick_ * 5) % 360);
        const quint16 currentX10 = static_cast<quint16>(48 + (canPdoTick_ % 6));
        const quint16 fault = lastEmcyCode_ == 0 ? 0 : 1;
        rsp.words = {speed, position, currentX10, fault};
        break;
    }
    case 0x70: {
        rsp.words = {canNodeState_, 1};
        break;
    }
    case 0x81: {
        if (req.words.isEmpty()) {
            rsp.status = 0x14;
            break;
        }
        lastEmcyCode_ = req.words.first();
        rsp.words = {lastEmcyCode_};
        break;
    }
    case 0x80: {
        if (lastEmcyCode_ == 0) {
            rsp.status = 0x12;
            break;
        }
        rsp.words = {lastEmcyCode_};
        lastEmcyCode_ = 0;
        break;
    }
    default:
        rsp.status = 0x13;
        break;
    }

    return buildCanopenFrame(kCanopenRspMagic, rsp);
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
    inputRegisters_.clear();

    // 03 保持寄存器：对齐 TEST1 的状态位地址。
    holdingRegisters_.insert(0x0001, 1);

    // 04 输入寄存器：对齐 TEST1 的位置/速度地址（以两个 16-bit 组成 32-bit）。
    inputRegisters_.insert(0x0101, 0x4248); // 50.0f high word
    inputRegisters_.insert(0x0102, 0x0000); // 50.0f low word
    inputRegisters_.insert(0x0103, 0x41F0); // 30.0f high word
    inputRegisters_.insert(0x0104, 0x0000); // 30.0f low word

    // 06/10 写寄存器默认区间。
    holdingRegisters_.insert(0x0201, 0);
    holdingRegisters_.insert(0x0202, 0);
    holdingRegisters_.insert(0x0301, 0);
    holdingRegisters_.insert(0x0302, 0);

    using namespace ModbusMotorRegisterMap;
    holdingRegisters_.insert(kFaultFlag, 0);
    holdingRegisters_.insert(kEnable, 0);
    holdingRegisters_.insert(kStartMotion, 0);
    holdingRegisters_.insert(kSetZero, 0);
    holdingRegisters_.insert(kClearFault, 0);
    holdingRegisters_.insert(kControlMode, static_cast<quint16>(0));
    holdingRegisters_.insert(kMoving, static_cast<quint16>(0));
    holdingRegisters_.insert(kAcceleration, 0);
    holdingRegisters_.insert(static_cast<quint16>(kAcceleration + 1), 0);
    holdingRegisters_.insert(kDeceleration, 0);
    holdingRegisters_.insert(static_cast<quint16>(kDeceleration + 1), 0);
    holdingRegisters_.insert(kRunTimeMs, 0);
    holdingRegisters_.insert(static_cast<quint16>(kRunTimeMs + 1), 0);
    holdingRegisters_.insert(kCurrentLoopKp, 0x3F80);
    holdingRegisters_.insert(static_cast<quint16>(kCurrentLoopKp + 1), 0x0000);
    holdingRegisters_.insert(kCurrentLoopKi, 0x4000);
    holdingRegisters_.insert(static_cast<quint16>(kCurrentLoopKi + 1), 0x0000);
    holdingRegisters_.insert(kCurrentLoopKf, 0x4040);
    holdingRegisters_.insert(static_cast<quint16>(kCurrentLoopKf + 1), 0x0000);
    holdingRegisters_.insert(kSpeedLoopKp, 0x3FC0);
    holdingRegisters_.insert(static_cast<quint16>(kSpeedLoopKp + 1), 0x0000);
    holdingRegisters_.insert(kSpeedLoopKi, 0x4020);
    holdingRegisters_.insert(static_cast<quint16>(kSpeedLoopKi + 1), 0x0000);
    holdingRegisters_.insert(kSpeedLoopKf, 0x4060);
    holdingRegisters_.insert(static_cast<quint16>(kSpeedLoopKf + 1), 0x0000);
    holdingRegisters_.insert(kPositionLoopKp, 0x4080);
    holdingRegisters_.insert(static_cast<quint16>(kPositionLoopKp + 1), 0x0000);
    holdingRegisters_.insert(kPositionLoopVelocityFeedforward, 0x40A0);
    holdingRegisters_.insert(static_cast<quint16>(kPositionLoopVelocityFeedforward + 1), 0x0000);
    holdingRegisters_.insert(kPositionLoopAccelerationFeedforward, 0x40C0);
    holdingRegisters_.insert(static_cast<quint16>(kPositionLoopAccelerationFeedforward + 1), 0x0000);

    inputRegisters_.insert(kCurrentFeedback, 0x3FC0);
    inputRegisters_.insert(static_cast<quint16>(kCurrentFeedback + 1), 0x0000);
}

void SimulatedTransport::writeHoldingRegister(quint16 address, quint16 value)
{
    holdingRegisters_.insert(address, value);

    using namespace ModbusMotorRegisterMap;
    if (address == kStartMotion) {
        holdingRegisters_.insert(kMoving, value == 0 ? 0 : 1);
    } else if (address == kClearFault && value != 0) {
        holdingRegisters_.insert(kFaultFlag, 0);
    } else if (address == kTargetPosition || address == static_cast<quint16>(kTargetPosition + 1)) {
        inputRegisters_.insert(static_cast<quint16>(kPositionFeedback + (address - kTargetPosition)), value);
    } else if (address == kTargetSpeed || address == static_cast<quint16>(kTargetSpeed + 1)) {
        inputRegisters_.insert(static_cast<quint16>(kSpeedFeedback + (address - kTargetSpeed)), value);
    } else if (address == kTargetCurrent || address == static_cast<quint16>(kTargetCurrent + 1)) {
        inputRegisters_.insert(static_cast<quint16>(kCurrentFeedback + (address - kTargetCurrent)), value);
    }
}

void SimulatedTransport::initCanObjects()
{
    canObjectDictionary_.clear();
    canObjectDictionary_.insert(canObjectKey(0x2000, 0), 1200);
    canObjectDictionary_.insert(canObjectKey(0x2001, 0), 45);
    canObjectDictionary_.insert(canObjectKey(0x2002, 0), 50);
    canObjectDictionary_.insert(canObjectKey(0x60FF, 0), 1200);
    canNodeState_ = 0x7F;
    lastEmcyCode_ = 0;
    canPdoTick_ = 0;
}

quint32 SimulatedTransport::canObjectKey(quint16 index, quint8 subIndex)
{
    return (static_cast<quint32>(index) << 8) | subIndex;
}
