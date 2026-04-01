#pragma once

#include "core/byte_buffer.h"
#include "core/protocol_types.h"

class IProtocolAdapter {
public:
    virtual ~IProtocolAdapter() = default;

    virtual ByteBuffer buildRequest(const Command &command) const = 0;
    virtual ProtocolResponse parseResponse(const ByteBuffer &buffer) const = 0;
    virtual RawError mapError(const RawError &rawError) const = 0;
};

