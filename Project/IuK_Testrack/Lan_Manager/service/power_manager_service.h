#ifndef POWER_MANAGER_SERVICE_H
#define POWER_MANAGER_SERVICE_H

#include "../dto/status_dto.h"
#include "../dto/power_supplies_dto.h"

#include "oatpp/web/protocol/http/Http.hpp"
#include "oatpp/core/macro/component.hpp"

#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/transport/TSocket.h>
#include <thrift/transport/TTransportUtils.h>

#include "../Power_Manager/gen-cpp/power_manager_types.h"
#include "../common/services_ports.h"

class PowerManagerService {
public:
    PowerManagerService();
    oatpp::List<oatpp::Object<PowerSuppliesDto>> power_supplies_get();
    oatpp::Object<StatusDto> power_supplies_update(const uint8_t ps_id, const uint16_t voltage);
    bool is_powersupply_available(int id);
};

#endif /* POWER_MANAGER_SERVICE_H */
