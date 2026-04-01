#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

struct Command {
    quint8 commandCode{0};
    quint16 index{0};
    QVector<quint16> words{};
};

struct ProtocolResponse {
    bool success{false};
    QByteArray payload{};
    int errorCode{0};
    QString errorMessage{};
};

struct RawError {
    int code{0};
    QString message{};
};

