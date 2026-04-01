#include "protocol/ethercat_coe_adapter.h"

ByteBuffer EthercatCoeAdapter::buildRequest(const Command &) const
{
    return ByteBuffer("ETHERCAT_DISABLED");
}

ProtocolResponse EthercatCoeAdapter::parseResponse(const ByteBuffer &) const
{
    ProtocolResponse response;
    response.success = false;
    response.errorCode = -1;
    response.errorMessage = "EtherCAT 为 v2 规划功能，v1.1 不可用";
    return response;
}

RawError EthercatCoeAdapter::mapError(const RawError &rawError) const
{
    RawError mapped = rawError;
    mapped.message = "EtherCAT 为 v2 规划功能，v1.1 不可用";
    return mapped;
}

