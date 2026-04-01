#pragma once

#include <memory>

#include "core/bus_types.h"
#include "transport/i_transport.h"

class TransportFactory {
public:
    static std::unique_ptr<ITransport> create(BusType busType, bool simulationMode);
};

