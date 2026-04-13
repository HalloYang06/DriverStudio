#include "protocol/modbus_rtu_adapter.h"

#include "core/modbus_rtu_codec.h"

ByteBuffer ModbusRtuAdapter::buildRequest(const Command &command) const
{
    if (command.nodeId == 0) {
        return {};
    }

    ByteBuffer frame;
    frame.append(static_cast<char>(command.nodeId));
    frame.append(static_cast<char>(command.commandCode));

    switch (command.commandCode) {
    case 0x03:
    case 0x04: {
        if (command.words.isEmpty() || command.words.first() == 0) {
            return {};
        }
        const quint16 quantity = command.words.first();
        frame.append(static_cast<char>((command.index >> 8) & 0xFF));
        frame.append(static_cast<char>(command.index & 0xFF));
        frame.append(static_cast<char>((quantity >> 8) & 0xFF));
        frame.append(static_cast<char>(quantity & 0xFF));
        break;
    }
    case 0x06: {
        if (command.words.isEmpty()) {
            return {};
        }
        const quint16 value = command.words.first();
        frame.append(static_cast<char>((command.index >> 8) & 0xFF));
        frame.append(static_cast<char>(command.index & 0xFF));
        frame.append(static_cast<char>((value >> 8) & 0xFF));
        frame.append(static_cast<char>(value & 0xFF));
        break;
    }
    case 0x10: {
        if (command.words.isEmpty() || command.words.size() > 0x7B) {
            return {};
        }
        const quint16 quantity = static_cast<quint16>(command.words.size());
        frame.append(static_cast<char>((command.index >> 8) & 0xFF));
        frame.append(static_cast<char>(command.index & 0xFF));
        frame.append(static_cast<char>((quantity >> 8) & 0xFF));
        frame.append(static_cast<char>(quantity & 0xFF));
        frame.append(static_cast<char>((quantity * 2) & 0xFF));
        for (const quint16 word : command.words) {
            frame.append(static_cast<char>((word >> 8) & 0xFF));
            frame.append(static_cast<char>(word & 0xFF));
        }
        break;
    }
    default:
        return {};
    }

    modbusAppendCrc(&frame);
    return frame;
}

ProtocolResponse ModbusRtuAdapter::parseResponse(const ByteBuffer &buffer) const
{
    ProtocolResponse response;
    response.payload = buffer;

    if (buffer.isEmpty()) {
        response.errorCode = 1;
        response.errorMessage = "空响应帧";
        return response;
    }

    if (!modbusHasValidCrc(buffer)) {
        response.errorCode = 2;
        response.errorMessage = "CRC 校验失败";
        return response;
    }

    response.nodeId = static_cast<quint8>(buffer.at(0));
    response.functionCode = static_cast<quint8>(buffer.at(1));

    if ((response.functionCode & 0x80U) != 0U) {
        if (buffer.size() < 5) {
            response.errorCode = 7;
            response.errorMessage = "异常响应长度错误";
            return response;
        }
        const int modbusException = static_cast<quint8>(buffer.at(2));
        const RawError mapped = mapError({modbusException, "Modbus 异常码"});
        response.errorCode = mapped.code;
        response.errorMessage = mapped.message;
        return response;
    }

    switch (response.functionCode) {
    case 0x03:
    case 0x04: {
        const int byteCount = static_cast<quint8>(buffer.at(2));
        if (buffer.size() != byteCount + 5 || (byteCount % 2) != 0) {
            response.errorCode = 3;
            response.errorMessage = response.functionCode == 0x03 ? "读保持寄存器响应长度错误" : "读输入寄存器响应长度错误";
            return response;
        }
        for (int i = 0; i < byteCount; i += 2) {
            const quint16 high = static_cast<quint8>(buffer.at(3 + i));
            const quint16 low = static_cast<quint8>(buffer.at(4 + i));
            response.words.push_back(static_cast<quint16>((high << 8) | low));
        }
        break;
    }
    case 0x06: {
        if (buffer.size() != 8) {
            response.errorCode = 4;
            response.errorMessage = "写单寄存器响应长度错误";
            return response;
        }
        const quint16 value = static_cast<quint16>((static_cast<quint8>(buffer.at(4)) << 8)
                                                   | static_cast<quint8>(buffer.at(5)));
        response.words.push_back(value);
        break;
    }
    case 0x10: {
        if (buffer.size() != 8) {
            response.errorCode = 5;
            response.errorMessage = "写多寄存器响应长度错误";
            return response;
        }
        const quint16 quantity = static_cast<quint16>((static_cast<quint8>(buffer.at(4)) << 8)
                                                      | static_cast<quint8>(buffer.at(5)));
        response.words.push_back(quantity);
        break;
    }
    default:
        response.errorCode = 6;
        response.errorMessage = "未知功能码";
        return response;
    }

    response.success = true;
    return response;
}

RawError ModbusRtuAdapter::mapError(const RawError &rawError) const
{
    RawError mapped = rawError;
    if (rawError.code == 0x01) {
        mapped.message = "非法功能码";
    } else if (rawError.code == 0x02) {
        mapped.message = "非法数据地址";
    } else if (rawError.code == 0x03) {
        mapped.message = "非法数据值";
    } else if (rawError.code == 0x04) {
        mapped.message = "从站设备故障";
    } else if (rawError.code == 0x05) {
        mapped.message = "从站确认";
    } else if (rawError.code == 0x06) {
        mapped.message = "从站忙";
    } else if (rawError.code == 0x08) {
        mapped.message = "存储奇偶校验错误";
    }
    return mapped;
}
