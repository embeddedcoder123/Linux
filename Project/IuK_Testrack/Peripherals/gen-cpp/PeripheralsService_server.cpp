#include "PeripheralsService.h"
#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/server/TSimpleServer.h>
#include <thrift/transport/TServerSocket.h>
#include <thrift/transport/TBufferTransports.h>

#include "../../include/json/json.hpp"

#include "../../common/services_ports.h"
#include "../MCP48FVB21.h"
#include "../ioexpanderlogic.h"
#include "../KLINE.h"
#include "../peripherals.h"
#include "../testbench_controller.h"

#include <iostream>
#include <thread>

using namespace ::apache::thrift;
using namespace ::apache::thrift::protocol;
using namespace ::apache::thrift::transport;
using namespace ::apache::thrift::server;

using namespace ::peripherals;
using namespace mcp48fvb21;
using namespace mcp2517fd_ext;
using namespace kline;
using namespace ioexpanderlogic;
using namespace peripherals_core;
using namespace testbench_controller;

using namespace std;
using json = nlohmann::json;

class PeripheralsServiceHandler : virtual public PeripheralsServiceIf {
 public:

  MCP48FVB21&              dac_controller_instance;
  IoExpanderLogic&         ioexp_controller_instance;
  Peripherals&             peripherals_instance;
  KLINE&                   kline_controller_instance;
  MCP2517FD_EXT&           can_external_instance;
  TestbenchController&     testbench_controller_instance;

  int32_t temperature;

  map<CAN_Device::type,string> can_names;
  vector<pair<CAN_Device::type,CAN_Message>> can_messages;

  PeripheralsServiceHandler() :
    dac_controller_instance(MCP48FVB21::get_instance()),
    ioexp_controller_instance(IoExpanderLogic::get_instance()),
    peripherals_instance(Peripherals::get_instance()),
    kline_controller_instance(KLINE::get_instance()),
    can_external_instance(MCP2517FD_EXT::get_instance()),
    testbench_controller_instance(TestbenchController::get_instance())
{
    temperature = 20; // 20 degrees celsius - default
    set_temperature(temperature);
  }

  int32_t get_temperature() {
    return temperature;
  }

  void set_temperature(const int32_t temp) {
    printf("set_temperature\n");
    temperature = temp;
    dac_controller_instance.write_temperature_register(temp);
  }

  void set_can_name(const CAN_Device::type dev, const std::string& name) {
    printf("set_can_name\n");
    peripherals_instance.set_can_name(dev,name);
  }

  void get_can_name(string& _return, const CAN_Device::type dev) {
    printf("get_can_name\n");
    _return = peripherals_instance.get_can_name(dev);
  }

  void get_can_messages(vector<CAN_Message> & _return, const CAN_Device::type dev) {
    peripherals_instance.get_can_messages(_return, dev);
  }

  void get_can_message(CAN_Message& _return, const CAN_Device::type dev, const int32_t number) {
    printf("get_can_message\n");
    _return = peripherals_instance.get_can_message(dev, number);
  }

  void set_can_message(std::string& _return, const CAN_Device::type dev, const CAN_Message& msg) {
    printf("set_can_message\n");
    peripherals_instance.set_can_message(dev, msg, _return);
  }

  bool start_cyclic_sending(const CAN_Device::type dev, const int32_t message_id) {
    printf("start_cyclic_sending\n");
    return peripherals_instance.start_cyclic_sending(dev, message_id);
  }

  void stop_cyclic_sending(const CAN_Device::type dev, const int32_t message_id) {
    printf("stop_cyclic_sending\n");
    peripherals_instance.stop_cyclic_sending(dev, message_id);
  }

  void delete_can_message(const CAN_Device::type dev, const int32_t message_id) {
    printf("delete_can_message\n");
    peripherals_instance.delete_can_message(dev, message_id);
  }

  void press_startstop()
  {
    peripherals_instance.press_startstop();
  }

  void can_send(const int32_t can_id, const string& hexbytes)
  {
    peripherals_instance.send_can_frame(can_id,hexbytes);
  }

  ClampMode::type get_clamp_mode() {
    return peripherals_instance.get_clamp_mode();
  }

  void set_clamp_mode(const ClampMode::type cm) {
    peripherals_instance.set_clamp_mode(cm);
  }

  void set_clamp30(const bool state)
  {
    cout << "clamp 30 set to " << state << endl;
    peripherals_instance.set_clamp30(state);
  }

  void set_clamp30b(const bool state)
  {
    peripherals_instance.set_clamp30b(state);
  }

  void set_clamp30f(const bool state)
  {
    peripherals_instance.set_clamp30f(state);
  }

  bool get_clamps_30() {
    return peripherals_instance.get_clamp30();
  }

  bool get_clamps_30b() {
    return peripherals_instance.get_clamp30b();
  }

  bool get_clamps_30f() {
    return peripherals_instance.get_clamp30f();
  }

  void save_settings() {
    printf("save_settings\n");
    ioexp_controller_instance.save_settings();
  }

  void load_settings() {
    printf("load_settings\n");
    ioexp_controller_instance.load_settings();
  }

  void reset_settings() {
    printf("reset_settings\n");
    ioexp_controller_instance.reset_settings();
  }

  int8_t get_io_state(const int8_t io, const int8_t port) {
    return ioexp_controller_instance.get_logical_io_state(port, io);
  }

  bool set_io_state(const int8_t io, const int8_t port, const bool state) {
    return ioexp_controller_instance.set_logical_io_state(io, port, state);
  }

  bool send_pulse(const int8_t io, const int8_t port, const int64_t long_msecs) {
    printf("send_pulse\n");
    return ioexp_controller_instance.send_pulse(io, port, long_msecs);
  }

  void get_all_io_states(std::string& _return) {
    _return = ioexp_controller_instance.get_all_io_states();
  }

  void start_auto_ecall() {
      printf("start_auto_ecall\n");
      kline_controller_instance.start_auto_ecall();
  }

  void start_cycle_with_signal(const std::string& signal) {
      printf("start_cycle_with_signal\n");
      kline_controller_instance.start_cycle_with_signal(signal);
  }

  void stop_auto_ecall() {
      printf("stop_auto_ecall\n");
      kline_controller_instance.stop_auto_ecall();
  }

  void stop_alive_msg() {
      printf("stop_alive_msg\n");
      kline_controller_instance.stop_alive_msg();
  }

  void start_alive_msg() {
      printf("start_alive_msg\n");
      kline_controller_instance.start_alive_msg();
  }

  void get_flaps(std::string& _return) {
    _return = ioexp_controller_instance.get_flaps();
  }

  void set_flaps(std::string& _return, const std::string& payload) {
    printf("set_flaps\n");
    _return = ioexp_controller_instance.set_flaps(payload);
  }

  void turnoff_power() {
    printf("turnoff_power\n");
    ioexp_controller_instance.turnoff_power();
  }

  bool is_sp25() {
    return ioexp_controller_instance.is_sp25();
  }

  bool is_ruko() {
    return peripherals_instance.is_ruko();
  }

  bool is_sec_io() {
    printf("is_sec_io\n");
    return ioexp_controller_instance.is_sec_io();
  }

  void get_pwf(std::string& _return) {
    _return = peripherals_instance.get_pwf();
  }

  bool set_pwf(const int8_t pwf) {
    printf("set_pwf\n");
    return peripherals_instance.set_pwf(pwf);
  }

  void get_pwf_code(std::string& _return) {
    _return = peripherals_instance.get_pwf_code();
  }

// Testbench Legacy interface
bool is_speaker_muted() {
    printf("is_speaker_muted\n");
    return testbench_controller_instance.is_speaker_muted();
  }

  bool set_mute_status() {
    printf("set_mute_status\n");
    return testbench_controller_instance.set_mute_status();
  }

  void get_all_ports(std::string& _return) {
    testbench_controller_instance.get_all_ports(_return);
  }

  void get_port(std::string& _return, const int16_t id) {
    return testbench_controller_instance.get_port(_return, id);
  }

  void update_port(portUpdateResp& _return, const std::string& update, const int16_t id) {
    return testbench_controller_instance.update_port( _return, update, id);
  }

  void get_microphone(Microphone& _return) {
    printf("get_microphone\n");
    testbench_controller_instance.get_microphone(_return);
  }

  bool set_microphone(const Microphone& mc) {
    printf("set_microphone\n");
    return testbench_controller_instance.set_microphone(mc);
  }

  void get_speaker(Speaker& _return) {
    printf("get_speaker\n");
    testbench_controller_instance.get_speaker(_return);
  }

  void set_speaker(const Speaker& spk) {
    printf("set_speaker\n");
    testbench_controller_instance.set_speaker(spk);
  }

  void get_mayday(MayDayStatus& _return) {
    testbench_controller_instance.get_mayday(_return);
  }

  void get_can2bcp(CAN2BCP& _return) {
    printf("get_can2bcp\n");
    testbench_controller_instance.get_can2bcp(_return);
  }

  void set_can2bcp(const CAN2BCP& c2b) {
    printf("set_can2bcp\n");
    testbench_controller_instance.set_can2bcp(c2b);
  }

  bool press_startstop_from_ui() {
    printf("press_startstop_from_ui\n");
    return testbench_controller_instance.press_startstop_from_ui();
  }

  bool press_startstop_from_pwf_flow() {
    return testbench_controller_instance.press_startstop_from_pwf_flow();
  }

  void get_io(IO& _return, const int8_t exp, const int8_t id) {
    testbench_controller_instance.get_io(_return, exp, id);
  }

  void dump_all_ios(std::string& _return) {
    testbench_controller_instance.dump_all_ios(_return);
  }

  bool set_io(const int8_t exp, const int8_t id, const bool state) {
    return testbench_controller_instance.set_io(exp, id, state);
  }

  bool send_io_pulse(const int8_t exp, const int8_t id, const int64_t msecs) {
    return testbench_controller_instance.send_io_pulse(exp,id,msecs);
  }

  void set_global_clamps(const bool kl30, const bool kl30b, const bool kl30f) {
    testbench_controller_instance.set_global_clamps(kl30, kl30b, kl30f);
  }

  void set_global_clamp_30(const bool status) {
    testbench_controller_instance.set_global_clamp_30(status);
  }

  void set_global_clamp_30b(const bool status) {
    testbench_controller_instance.set_global_clamp_30b(status);
  }

  void set_global_clamp_30f(const bool status) {
    testbench_controller_instance.set_global_clamp_30f(status);
  }

  void trigger_button(const int8_t id) {
    peripherals_instance.trigger_button(id);
  }

};

int main(int argc, char **argv) {
  int port = PERIPHERALS_PORT;
  printf("Port: %d", port);

  ::apache::thrift::stdcxx::shared_ptr<PeripheralsServiceHandler> handler(new PeripheralsServiceHandler());
  ::apache::thrift::stdcxx::shared_ptr<TProcessor> processor(new PeripheralsServiceProcessor(handler));
  ::apache::thrift::stdcxx::shared_ptr<TServerTransport> serverTransport(new TServerSocket(port));
  ::apache::thrift::stdcxx::shared_ptr<TTransportFactory> transportFactory(new TBufferedTransportFactory());
  ::apache::thrift::stdcxx::shared_ptr<TProtocolFactory> protocolFactory(new TBinaryProtocolFactory());

  TSimpleServer server(processor, serverTransport, transportFactory, protocolFactory);

  server.serve();
  printf("exited?");
  sleep(3);
  return 0;
}

