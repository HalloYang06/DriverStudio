#include "factory/protocol_adapter_factory.h"

#include "protocol/canopen_adapter.h"
#include "protocol/ethercat_coe_adapter.h"
#include "protocol/modbus_rtu_adapter.h"

std::unique_ptr<IProtocolAdapter> ProtocolAdapterFactory::create(BusType busType)
{
    switch (busType) {
    case BusType::Rs485:
        return std::make_unique<ModbusRtuAdapter>();
    case BusType::Can:
        return std::make_unique<CanopenAdapter>();
    case BusType::Ethercat:
        return std::make_unique<EthercatCoeAdapter>();
    }
    return nullptr;
}

