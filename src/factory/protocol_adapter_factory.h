#pragma once

#include <memory>

#include "core/bus_types.h"
#include "protocol/i_protocol_adapter.h"

class ProtocolAdapterFactory {
public:
    static std::unique_ptr<IProtocolAdapter> create(BusType busType);
};

