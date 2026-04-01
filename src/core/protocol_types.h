#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>

struct Command {
    quint8 nodeId{1};
    quint8 commandCode{0};
    quint16 index{0};
    QVector<quint16> words{};
};

struct ProtocolResponse {
    bool success{false};
    quint8 nodeId{0};
    quint8 functionCode{0};
    QByteArray payload{};
    QVector<quint16> words{};
    int errorCode{0};
    QString errorMessage{};
};

struct RawError {
    int code{0};
    QString message{};
};

