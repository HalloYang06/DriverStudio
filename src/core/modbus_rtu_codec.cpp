#include "core/modbus_rtu_codec.h"

quint16 modbusCrc16(const ByteBuffer &data, int length)
{
    const int actualLength = (length < 0 || length > data.size()) ? data.size() : length;
    quint16 crc = 0xFFFF;
    for (int i = 0; i < actualLength; ++i) {
        crc ^= static_cast<quint8>(data.at(i));
        for (int j = 0; j < 8; ++j) {
            if ((crc & 0x0001) != 0) {
                crc = static_cast<quint16>((crc >> 1) ^ 0xA001);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

void modbusAppendCrc(ByteBuffer *frame)
{
    if (frame == nullptr) {
        return;
    }

    const quint16 crc = modbusCrc16(*frame);
    frame->append(static_cast<char>(crc & 0xFF));
    frame->append(static_cast<char>((crc >> 8) & 0xFF));
}

bool modbusHasValidCrc(const ByteBuffer &frame)
{
    if (frame.size() < 4) {
        return false;
    }
    const quint16 expected = modbusCrc16(frame, frame.size() - 2);
    const quint16 actual = static_cast<quint8>(frame.at(frame.size() - 2))
                           | (static_cast<quint16>(static_cast<quint8>(frame.at(frame.size() - 1))) << 8);
    return expected == actual;
}
