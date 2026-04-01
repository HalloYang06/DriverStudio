#pragma once

#include "protocol/i_protocol_adapter.h"

class EthercatCoeAdapter : public IProtocolAdapter {
public:
    ByteBuffer buildRequest(const Command &command) const override;
    ProtocolResponse parseResponse(const ByteBuffer &buffer) const override;
    RawError mapError(const RawError &rawError) const override;
};

