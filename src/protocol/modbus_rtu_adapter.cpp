#include "protocol/modbus_rtu_adapter.h"

ByteBuffer ModbusRtuAdapter::buildRequest(const Command &command) const
{
    ByteBuffer frame;
    frame.append(static_cast<char>(command.commandCode));
    frame.append(static_cast<char>((command.index >> 8) & 0xFF));
    frame.append(static_cast<char>(command.index & 0xFF));
    for (const quint16 word : command.words) {
        frame.append(static_cast<char>((word >> 8) & 0xFF));
        frame.append(static_cast<char>(word & 0xFF));
    }
    return frame;
}

ProtocolResponse ModbusRtuAdapter::parseResponse(const ByteBuffer &buffer) const
{
    ProtocolResponse response;
    response.success = !buffer.isEmpty();
    response.payload = buffer;
    if (!response.success) {
        response.errorCode = 1;
        response.errorMessage = "空响应帧";
    }
    return response;
}

RawError ModbusRtuAdapter::mapError(const RawError &rawError) const
{
    RawError mapped = rawError;
    if (rawError.code == 0x01) {
        mapped.message = "非法功能码";
    } else if (rawError.code == 0x02) {
        mapped.message = "非法数据地址";
    }
    return mapped;
}

