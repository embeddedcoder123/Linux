#ifndef SYSTEM_MONITOR_SERVICE_H
#define SYSTEM_MONITOR_SERVICE_H

#include "../dto/custom_text_dto.h"
#include "../dto/system_info_dto.h"
#include "../dto/status_dto.h"
#include "../dto/time_dto.h"

#include "oatpp/web/protocol/http/Http.hpp"
#include "oatpp/core/macro/component.hpp"

#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/transport/TSocket.h>
#include <thrift/transport/TTransportUtils.h>

#include "../common/services_ports.h"
#include "../../common/exec.h"

class SystemMonitorService {
public:
    SystemMonitorService();
    oatpp::Object<StatusDto> custom_text_update(const oatpp::Object<CustomTextDto> dto);
    oatpp::Object<CustomTextDto> custom_text_get();

    oatpp::List<oatpp::Object<SystemInfoDto>> system_info_get();
    oatpp::Object<StatusDto> factory_reset_post();
    oatpp::Object<StatusDto> reboot_post();
    void set_time(const oatpp::Object<TimeDto> dto);
    oatpp::Object<TimeDto> get_time();
};

#endif /* SYSTEM_MONITOR_SERVICE_H */
