#include "factory/transport_factory.h"

#include "transport/can_transport.h"
#include "transport/ethercat_transport.h"
#include "transport/serial_rtu_transport.h"
#include "transport/simulated_transport.h"

std::unique_ptr<ITransport> TransportFactory::create(BusType busType, bool simulationMode)
{
    if (simulationMode) {
        return std::make_unique<SimulatedTransport>();
    }

    switch (busType) {
    case BusType::Rs485:
        return std::make_unique<SerialRtuTransport>();
    case BusType::Can:
        return std::make_unique<CanTransport>();
    case BusType::Ethercat:
        return std::make_unique<EthercatTransport>();
    }
    return nullptr;
}

