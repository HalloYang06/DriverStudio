#include "protocol/canopen_adapter.h"

ByteBuffer CanopenAdapter::buildRequest(const Command &command) const
{
    ByteBuffer frame;
    frame.append("SDO");
    frame.append(static_cast<char>(command.commandCode));
    frame.append(static_cast<char>((command.index >> 8) & 0xFF));
    frame.append(static_cast<char>(command.index & 0xFF));
    return frame;
}

ProtocolResponse CanopenAdapter::parseResponse(const ByteBuffer &buffer) const
{
    ProtocolResponse response;
    response.success = buffer.startsWith("SIM_ACK") || buffer.startsWith("CAN") || !buffer.isEmpty();
    response.payload = buffer;
    if (!response.success) {
        response.errorCode = 1;
        response.errorMessage = "CANopen 响应无效";
    }
    return response;
}

RawError CanopenAdapter::mapError(const RawError &rawError) const
{
    RawError mapped = rawError;
    if (rawError.code == 0x8130) {
        mapped.message = "Heartbeat 超时";
    }
    return mapped;
}

