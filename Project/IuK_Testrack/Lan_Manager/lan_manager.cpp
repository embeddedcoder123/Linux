#include "lan_manager_component.h"

#define LOG(...) OATPP_LOGD(__FILE__, __VA_ARGS__)

#include "controller/static_controller.h"
/* Pleace to include controllers */
#include "controller/custom_text_controller.h"
#include "controller/system_info_controller.h"
#include "controller/factory_reset_controller.h"
#include "controller/reboot_controller.h"
#include "controller/power_supplies_controller.h"
#include "controller/can_controller.h"
#include "controller/io_controller.h"
#include "controller/flaps_controller.h"
#include "controller/temperature_controller.h"
#include "controller/efuse_controller.h"
#include "controller/pwf_controller.h"
#include "controller/microphone_controller.h"
#include "controller/speaker_controller.h"
#include "controller/startstop_controller.h"
#include "controller/can2bcp_controller.h"
#include "controller/obd_eth_controller.h"
#include "controller/alive_msg_controller.h"
#include "controller/ecall_controller.h"
#include "controller/internal_ecall_controller.h"
#include "controller/mayday_status_controller.h"
#include "controller/service_pack_controller.h"
#include "controller/auto_ecall_controller.h"
#include "controller/usersetting_controller.h"
#include "controller/flashmode_controller.h"
#include "controller/ios_id_controller.h"
#include "controller/clamp_controller.h"
#include "controller/ethernet_controller.h"
#include "controller/ports_controller.h"
#include "controller/trigger_button_controller.h"
#include "controller/time_sync.h"
#include "controller/book_bench_controller.h"
//#include "oatpp-swagger/Controller.hpp"
#include "oatpp/network/Server.hpp"

#include <iostream>

int main(int argc, const char *argv[]) {
    oatpp::base::Environment::init();


OATPP_LOGD("Server", "Test");
    LanManagerComponent components;

    auto router = components.http_router.getObject();
  //  auto doc_endpoints = oatpp::swagger::Controller::Endpoints::createShared();

    auto static_controller = StaticController::createShared();
    static_controller->addEndpointsToRouter(router);

    //OATPP_COMPONENT(std::shared_ptr<oatpp::web::server::HttpRouter>, router);

//    doc_endpoints.append(router->addController(UserController::createShared())->getEndpoints());

    /* Place to add controllers */
    auto custom_text_controller = CustomTextController::createShared();
    custom_text_controller->addEndpointsToRouter(router);
   // doc_endpoints->pushBackAll(custom_text_controller->getEndpoints());

    auto system_info_controller = systeminfoController::createShared();
    system_info_controller->addEndpointsToRouter(router);
   // doc_endpoints->pushBackAll(system_info_controller->getEndpoints());

    auto factory_reset_controller = factoryresetController::createShared();
    factory_reset_controller->addEndpointsToRouter(router);
   // doc_endpoints->pushBackAll(factory_reset_controller->getEndpoints());

    auto reboot_controller = rebootController::createShared();
    reboot_controller->addEndpointsToRouter(router);
   // doc_endpoints->pushBackAll(reboot_controller->getEndpoints());

    auto power_supplies_controller = powersuppliesController::createShared();
    power_supplies_controller->addEndpointsToRouter(router);
   // doc_endpoints->pushBackAll(power_supplies_controller->getEndpoints());

    auto can_controller = CanController::createShared();
    can_controller->addEndpointsToRouter(router);

    auto io_controller = IoController::createShared();
    io_controller->addEndpointsToRouter(router);

    auto flaps_controller = FlapsController::createShared();
    flaps_controller->addEndpointsToRouter(router);

    auto temperature_controller = TemperatureController::createShared();
    temperature_controller->addEndpointsToRouter(router);

    auto efuse_controller = EfuseController::createShared();
    efuse_controller->addEndpointsToRouter(router);

    auto pwf_controller = PwfController::createShared();
    pwf_controller->addEndpointsToRouter(router);

    auto microphone_controller = MicrophoneController::createShared();
    microphone_controller->addEndpointsToRouter(router);

    auto speaker_controller = SpeakerController::createShared();
    speaker_controller->addEndpointsToRouter(router);

    auto startstop_controller = StartstopController::createShared();
    startstop_controller->addEndpointsToRouter(router);

    auto can2bcp_controller = Can2bcpController::createShared();
    can2bcp_controller->addEndpointsToRouter(router);

    auto obdeth_controller = ObdethController::createShared();
    obdeth_controller->addEndpointsToRouter(router);

    auto alivemsg_controller = AlivemsgController::createShared();
    alivemsg_controller->addEndpointsToRouter(router);

    auto ecall_controller = EcallController::createShared();
    ecall_controller->addEndpointsToRouter(router);

    auto internalecall_controller = InternalecallController::createShared();
    internalecall_controller->addEndpointsToRouter(router);

    auto maydaystatus_controller = MaydaystatusController::createShared();
    maydaystatus_controller->addEndpointsToRouter(router);

    auto servicepack_controller = ServicepackController::createShared();
    servicepack_controller->addEndpointsToRouter(router);

    auto autoecall_controller = AutoecallController::createShared();
    autoecall_controller->addEndpointsToRouter(router);

    auto usersetting_controller = UsersettingController::createShared();
    usersetting_controller->addEndpointsToRouter(router);

    auto flashmode_controller = FlashmodeController::createShared();
    flashmode_controller->addEndpointsToRouter(router);

    auto iosid_controller = IosidController::createShared();
    iosid_controller->addEndpointsToRouter(router);

    auto clamp_controller = ClampController::createShared();
    clamp_controller->addEndpointsToRouter(router);

    auto ethernet_controller = EthernetwakeupController::createShared();
    ethernet_controller->addEndpointsToRouter(router);

    auto ports_controller = PortsController::createShared();
    ports_controller->addEndpointsToRouter(router);

    auto trigger_button_controller = TriggerButtonController::createShared();
    trigger_button_controller->addEndpointsToRouter(router);

    auto time_sync_controller = TimeSyncController::createShared();
    time_sync_controller->addEndpointsToRouter(router);

    auto book_bench_controller = BookBenchController::createShared();
    book_bench_controller->addEndpointsToRouter(router);
  //  auto swagger_controller = oatpp::swagger::Controller::createShared(doc_endpoints);
  //  swagger_controller->addEndpointsToRouter(router);

    OATPP_COMPONENT(std::shared_ptr<oatpp::network::ConnectionHandler>, connection_handler);
    // OATPP_COMPONENT(std::shared_ptr<oatpp::network::ServerConnectionProvider>, connection_provider);

    auto connection_provider = oatpp::network::tcp::server::ConnectionProvider::createShared(
                                    {"0.0.0.0", 8080, oatpp::network::Address::IP_4});


    oatpp::network::Server server(connection_provider, connection_handler);

    OATPP_LOGD("Server", "Running on port %s...", connection_provider->getProperty("port").toString()->c_str());
    server.run();

    oatpp::base::Environment::destroy();
    return 0;
}
