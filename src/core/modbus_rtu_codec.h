#pragma once

#include "core/byte_buffer.h"

quint16 modbusCrc16(const ByteBuffer &data, int length = -1);
void modbusAppendCrc(ByteBuffer *frame);
bool modbusHasValidCrc(const ByteBuffer &frame);
