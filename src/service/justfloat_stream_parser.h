#pragma once

#include <optional>

#include <QByteArray>
#include <QString>
#include <QVector>

class JustFloatStreamParser {
public:
    std::optional<QVector<float>> pushBytes(const QByteArray &chunk, QString *error = nullptr);
    void reset();

private:
    QByteArray buffer_{};
};
