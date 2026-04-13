#include "service/justfloat_stream_parser.h"

#include <cstring>

std::optional<QVector<float>> JustFloatStreamParser::pushBytes(const QByteArray &chunk, QString *error)
{
    static const QByteArray kFooter = QByteArray::fromHex("0000807F");
    buffer_.append(chunk);

    const int marker = buffer_.indexOf(kFooter);
    if (marker < 0) {
        return std::nullopt;
    }

    const QByteArray payload = buffer_.left(marker);
    buffer_.remove(0, marker + kFooter.size());

    if (payload.size() % static_cast<int>(sizeof(float)) != 0) {
        if (error != nullptr) {
            *error = "JustFloat payload length must be divisible by 4";
        }
        return std::nullopt;
    }

    QVector<float> values;
    values.reserve(payload.size() / static_cast<int>(sizeof(float)));
    for (int i = 0; i < payload.size(); i += static_cast<int>(sizeof(float))) {
        float value = 0.0F;
        std::memcpy(&value, payload.constData() + i, sizeof(value));
        values.push_back(value);
    }
    return values;
}

void JustFloatStreamParser::reset()
{
    buffer_.clear();
}
