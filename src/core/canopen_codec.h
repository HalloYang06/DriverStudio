#pragma once

#include <QString>
#include <QVector>

#include "core/byte_buffer.h"

struct CanopenWireFrame {
    quint8 nodeId{0};
    quint8 commandCode{0};
    quint8 status{0};
    quint16 index{0};
    QVector<quint16> words{};
};

quint8 canopenChecksum(const ByteBuffer &frame, int length = -1);
ByteBuffer buildCanopenFrame(quint8 magic, const CanopenWireFrame &frame);
bool parseCanopenFrame(const ByteBuffer &raw, quint8 expectedMagic, CanopenWireFrame *frame, QString *error = nullptr);
