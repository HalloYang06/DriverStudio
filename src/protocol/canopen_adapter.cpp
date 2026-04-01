#include "protocol/canopen_adapter.h"

#include "core/canopen_codec.h"

namespace {

constexpr quint8 kCanopenReqMagic = 0xCA;
constexpr quint8 kCanopenRspMagic = 0xCB;

} // namespace

ByteBuffer CanopenAdapter::buildRequest(const Command &command) const
{
    if (command.nodeId == 0) {
        return {};
    }

    CanopenWireFrame frame;
    frame.nodeId = command.nodeId;
    frame.commandCode = command.commandCode;
    frame.status = 0;
    frame.index = command.index;
    frame.words = command.words;
    return buildCanopenFrame(kCanopenReqMagic, frame);
}

ProtocolResponse CanopenAdapter::parseResponse(const ByteBuffer &buffer) const
{
    ProtocolResponse response;
    response.payload = buffer;

    CanopenWireFrame frame;
    QString parseError;
    if (!parseCanopenFrame(buffer, kCanopenRspMagic, &frame, &parseError)) {
        response.errorCode = 1;
        response.errorMessage = parseError;
        return response;
    }

    response.nodeId = frame.nodeId;
    response.functionCode = frame.commandCode;
    response.words = frame.words;

    if (frame.status != 0) {
        const RawError mapped = mapError({frame.status, "CANopen 协议错误"});
        response.errorCode = mapped.code;
        response.errorMessage = mapped.message;
        return response;
    }

    response.success = true;
    return response;
}

RawError CanopenAdapter::mapError(const RawError &rawError) const
{
    RawError mapped = rawError;
    if (rawError.code == 0x10) {
        mapped.message = "SDO 对象不存在";
    } else if (rawError.code == 0x11) {
        mapped.message = "Heartbeat 超时";
    } else if (rawError.code == 0x12) {
        mapped.message = "无 EMCY 故障";
    } else if (rawError.code == 0x13) {
        mapped.message = "CANopen 命令不支持";
    } else if (rawError.code == 0x14) {
        mapped.message = "CANopen 负载非法";
    }
    return mapped;
}
