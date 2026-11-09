#ifndef PERIPHERALS_SERVICE_H
#define PERIPHERALS_SERVICE_H

#include "oatpp/web/protocol/http/Http.hpp"
#include "oatpp/core/macro/component.hpp"

#include "../dto/can_message_dto.h"
#include "../dto/flaps_dto.h"
#include "../dto/status_dto.h"
#include "../dto/service_pack_dto.h"
#include "../dto/auto_ecall_dto.h"
#include "../dto/ios_id_dto.h"
#include "../dto/mayday_status_dto.h"
#include "../dto/ports_dto.h"

#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/transport/TSocket.h>
#include <thrift/transport/TTransportUtils.h>

#include "../Peripherals/gen-cpp/PeripheralsService.h"
#include "../common/services_ports.h"

class PeripheralsService {
public:
    PeripheralsService();

    std::string get_can_name(uint8_t id);
    bool set_can_name(uint8_t id, std::string name);
    oatpp::List<oatpp::Object<CanMessageDto>> get_can_message_list(uint8_t id);
    oatpp::Object<CanMessageDto> get_can_message(uint8_t id, uint16_t msg_idx);
    oatpp::Object<StatusDto> set_can_message(uint8_t id, oatpp::Object<CanMessageDto>);
    bool start_can_msg(uint8_t id, uint16_t idx);
    bool stop_can_msg(uint8_t id, uint16_t idx);
    bool delete_can_msg(uint8_t id, uint16_t idx);

    std::string ios_get();

    std::string flaps_get();
    bool flaps_update(const std::string payload, std::string &status);

    std::int32_t temperature_get();
    std::int32_t temperature_update(int32_t temp);

    std::string get_efuse();

    std::string pwfcode_get();
    std::string pwfmode_get();
    oatpp::Object<StatusDto> pwfmode_set(const uint8_t pwfcode);

    oatpp::Object<StatusDto> alivemsg_on_post();
    oatpp::Object<StatusDto> alivemsg_off_post();

    oatpp::Object<ServicepackDto> service_pack_get();

    oatpp::Object<StatusDto> autoecall_on_post(const oatpp::Object<autoEcallDto> dto);
    oatpp::Object<StatusDto> autoecall_on_post();
    oatpp::Object<StatusDto> autoecall_off_post();

    oatpp::Object<StatusDto> usersetting_save_post();
    oatpp::Object<StatusDto> usersetting_apply_post();
    oatpp::Object<StatusDto> usersetting_reset_post();

    std::string clamp_mode_get();
    bool is_manual_mode();
    oatpp::Object<StatusDto> clamp_mode_update(const std::string dto);
    std::string clamp_all_get();
    std::string clamp_30_get();
    std::string clamp_30b_get();
    std::string clamp_30f_get();
    std::string clamp_30_update(const std::string body);
    std::string clamp_30b_update(const std::string body);
    std::string clamp_30f_update(const std::string body);

    oatpp::Object<IosidDto> ios_id_get(uint8_t idx);
    oatpp::Object<IosidDto> ios_id_update(uint8_t id, const bool status);

    std::string microphone_get();
    std::string microphone_update(const std::string body);

    std::string speakermute_get();
    std::string speakermute_post();
    std::string speakermute_update();
    std::string speakerunmute_update();
    std::string speaker_get();
    std::string speaker_update(std::string body);

    oatpp::Object<StatusDto> start_stop_post();

    std::string can2bcp_get();
    std::string can2bcp_update(std::string body);

    std::string obdeth_wakeup_get();
    std::string obdeth_update(std::string dto);

    oatpp::Object<StatusDto> ethernet_wakeup_post();

    bool internalEcallConnected = false;
    oatpp::Object<StatusDto> ecall_post(const std::string body);

    oatpp::Object<StatusDto> internalecall_on_post();
    oatpp::Object<StatusDto> internalecall_off_post();
    std::string internalecall_status_get();

    oatpp::Object<MaydaystatusDto> mayday_status_get();

    std::string ports_get();
    std::string portid_get(const uint16_t i_dec);
    std::string portid_update(const uint16_t i_dec, std::string body);
    bool trigger_button(const uint8_t id);
};

#endif /* PERIPHERALS_SERVICE_H */
