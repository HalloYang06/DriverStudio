#include "core/canopen_codec.h"

namespace {

bool setError(const QString &message, QString *error)
{
    if (error != nullptr) {
        *error = message;
    }
    return false;
}

} // namespace

quint8 canopenChecksum(const ByteBuffer &frame, int length)
{
    const int actualLength = (length < 0 || length > frame.size()) ? frame.size() : length;
    quint8 checksum = 0;
    for (int i = 0; i < actualLength; ++i) {
        checksum ^= static_cast<quint8>(frame.at(i));
    }
    return checksum;
}

ByteBuffer buildCanopenFrame(quint8 magic, const CanopenWireFrame &frame)
{
    ByteBuffer raw;
    raw.append(static_cast<char>(magic));
    raw.append(static_cast<char>(frame.nodeId));
    raw.append(static_cast<char>(frame.commandCode));
    raw.append(static_cast<char>(frame.status));
    raw.append(static_cast<char>((frame.index >> 8) & 0xFF));
    raw.append(static_cast<char>(frame.index & 0xFF));
    raw.append(static_cast<char>(frame.words.size() & 0xFF));
    for (const quint16 word : frame.words) {
        raw.append(static_cast<char>((word >> 8) & 0xFF));
        raw.append(static_cast<char>(word & 0xFF));
    }
    raw.append(static_cast<char>(canopenChecksum(raw)));
    return raw;
}

bool parseCanopenFrame(const ByteBuffer &raw, quint8 expectedMagic, CanopenWireFrame *frame, QString *error)
{
    if (raw.size() < 8) {
        return setError("CANopen 帧长度不足", error);
    }

    if (static_cast<quint8>(raw.at(0)) != expectedMagic) {
        return setError("CANopen 帧魔数错误", error);
    }

    const quint8 actualChecksum = static_cast<quint8>(raw.back());
    const quint8 expectedChecksum = canopenChecksum(raw, raw.size() - 1);
    if (actualChecksum != expectedChecksum) {
        return setError("CANopen 帧校验失败", error);
    }

    const int wordCount = static_cast<quint8>(raw.at(6));
    const int expectedSize = 8 + wordCount * 2;
    if (raw.size() != expectedSize) {
        return setError("CANopen 帧长度与字数不一致", error);
    }

    if (frame == nullptr) {
        return true;
    }

    frame->nodeId = static_cast<quint8>(raw.at(1));
    frame->commandCode = static_cast<quint8>(raw.at(2));
    frame->status = static_cast<quint8>(raw.at(3));
    frame->index = static_cast<quint16>((static_cast<quint8>(raw.at(4)) << 8)
                                        | static_cast<quint8>(raw.at(5)));
    frame->words.clear();
    frame->words.reserve(wordCount);
    for (int i = 0; i < wordCount; ++i) {
        const int offset = 7 + i * 2;
        const quint16 word = static_cast<quint16>((static_cast<quint8>(raw.at(offset)) << 8)
                                                  | static_cast<quint8>(raw.at(offset + 1)));
        frame->words.push_back(word);
    }
    return true;
}
