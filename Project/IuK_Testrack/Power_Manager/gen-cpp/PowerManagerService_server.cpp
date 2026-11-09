#include "PowerManagerService.h"
#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/server/TSimpleServer.h>
#include <thrift/transport/TServerSocket.h>
#include <thrift/transport/TBufferTransports.h>
#include <thrift/transport/TSocket.h>

#include "../Peripherals/gen-cpp/PeripheralsService.h"
#include "../Peripherals/gen-cpp/peripherals_types.h"

#include "../common/services_ports.h"
#include "../power_manager.h"
#include "../emc2301.h"
#include "../MCP45HVX1.h"
#include "../TLV2548QDW.h"
#include "power_manager_types.h"
#include <iostream>
#include <mutex>

using namespace ::apache::thrift;
using namespace ::apache::thrift::protocol;
using namespace ::apache::thrift::transport;
using namespace ::apache::thrift::server;

using namespace ::power_manager;
using namespace ::peripherals;
using namespace ::emc2301;
using namespace ::mcp45hvx1;
using namespace std;

#define NMB_POWER_SUPPLIES 5
/* Offset is used only for new version of HW. Old version has not connected potentiometers and this feature is used to recognize type of HW. */
#define POT_CURRENT_OFFSET 168

class PowerManagerServiceHandler : virtual public PowerManagerServiceIf {

  shared_ptr<PowerManager> power_manager_instance;
  shared_ptr<EMC2301> fan_manager_instance;
  PowerSupply supplies[NMB_POWER_SUPPLIES];

  uint8_t psu_validation_errors = 0;
  MCP45HVX1 potentiometer_controller = MCP45HVX1(1200);

  shared_ptr<thread> voltage_checker_loop;

  tlv2548qdw::TLV2548QDW& adc_controller_instance;

  void refresh_adc_readings() {
    // re-check if active - with tolerance of 5 attempts.
    if (psu_validation_errors < 5)
    {
        if (power_manager_instance->validate_psu())
        {
            psu_validation_errors = 0;
            supplies[1].is_active = true;
        }
        else
        {
            psu_validation_errors++;
            supplies[1].is_active = false;
        }
    }
    else
    {
        supplies[1].is_active = false;
    }
    try {
        // fix
        supplies[0].voltage = adc_controller_instance.read_input_channel(tlv2548qdw::InputChannel::ANALOG_INPUT_CHANNEL_4); // (ANALOG_INPUT_CHANNEL_4);
        supplies[0].current = adc_controller_instance.read_input_channel(tlv2548qdw::InputChannel::ANALOG_INPUT_CHANNEL_2); // (ANALOG_INPUT_CHANNEL_2);
        if(potentiometer_controller.is_var_pot_active()) {
                supplies[0].current = (supplies[0].current > POT_CURRENT_OFFSET) ? supplies[0].current - POT_CURRENT_OFFSET : 0;
            }

        // var
        supplies[1].voltage = adc_controller_instance.read_input_channel(tlv2548qdw::InputChannel::ANALOG_INPUT_CHANNEL_6); // (ANALOG_INPUT_CHANNEL_6);
        supplies[1].current = adc_controller_instance.read_input_channel(tlv2548qdw::InputChannel::ANALOG_INPUT_CHANNEL_5); // (ANALOG_INPUT_CHANNEL_5);
        if(supplies[1].is_active && potentiometer_controller.is_var_pot_active()) {
            supplies[2].is_active = false;
            supplies[1].current = (supplies[1].current > POT_CURRENT_OFFSET) ? supplies[1].current - POT_CURRENT_OFFSET : 0;
            potentiometer_controller.actuate_uvar(supplies[1].voltage);
        }
        if (!supplies[1].is_active && (supplies[1].voltage > 500)) {
            supplies[2].is_active = true;
            supplies[2].voltage = supplies[1].voltage; // (ANALOG_INPUT_CHANNEL_6);
            supplies[2].current = supplies[1].current; // (ANALOG_INPUT_CHANNEL_5);
            if(potentiometer_controller.is_var_pot_active()) {
                supplies[2].current = (supplies[2].current > POT_CURRENT_OFFSET) ? supplies[2].current - POT_CURRENT_OFFSET : 0;
            }
        }

        // ext
        supplies[3].voltage = adc_controller_instance.read_input_channel(tlv2548qdw::InputChannel::ANALOG_INPUT_CHANNEL_7); // (ANALOG_INPUT_CHANNEL_7);
        supplies[3].current = adc_controller_instance.read_input_channel(tlv2548qdw::InputChannel::ANALOG_INPUT_CHANNEL_3); // (ANALOG_INPUT_CHANNEL_3);
        if(potentiometer_controller.is_ext_pot_active()) {
            supplies[3].current = (supplies[3].current > POT_CURRENT_OFFSET) ? supplies[3].current - POT_CURRENT_OFFSET : 0;
            potentiometer_controller.actuate_uext(supplies[3].voltage);
        }

        // mess
        supplies[4].voltage = adc_controller_instance.read_input_channel(tlv2548qdw::InputChannel::ANALOG_INPUT_CHANNEL_0); // (ANALOG_INPUT_CHANNEL_0);
        supplies[4].current = adc_controller_instance.read_input_channel(tlv2548qdw::InputChannel::ANALOG_INPUT_CHANNEL_1); // (ANALOG_INPUT_CHANNEL_1);
        if(potentiometer_controller.is_var_pot_active()) {
            supplies[4].current = (supplies[4].current > POT_CURRENT_OFFSET) ? supplies[4].current - POT_CURRENT_OFFSET : 0;
        }

    } catch (TException& tx) {
        cout << "Error while probing voltage/current from ADC. (" << tx.what() << ")" << endl;
    }
  }

 public:

  PowerManagerServiceHandler() : adc_controller_instance(tlv2548qdw::TLV2548QDW::get_instance()) {
    power_manager_instance = make_shared<PowerManager>();
    fan_manager_instance = make_shared<EMC2301>();

    supplies[0].id = 0;
    supplies[0].name = "fix";
    supplies[0].voltage = 0;
    supplies[0].current = 0;
    supplies[0].isControllable = false;
    supplies[0].is_active = true;

    supplies[1].id = 1;
    supplies[1].name = "var";
    supplies[1].voltage = 0;
    supplies[1].current = 0;
    supplies[1].isControllable = true;
    supplies[1].is_active = power_manager_instance->validate_psu();

    supplies[2].id = 1;
    supplies[2].name = "fix2";
    supplies[2].voltage = 0;
    supplies[2].current = 0;
    supplies[2].isControllable = false;
    supplies[2].is_active = false;

    supplies[3].id = 3; //2; it is a workaround
    supplies[3].name = "ext";
    supplies[3].voltage = 0;
    supplies[3].current = 0;
    supplies[3].isControllable = false;
    supplies[3].is_active = true; //always show

    supplies[4].id = 4;
    supplies[4].name = "mess";
    supplies[4].voltage = 0;
    supplies[4].current = 0;
    supplies[4].isControllable = false;
    supplies[4].is_active = true; //always show


    voltage_checker_loop = shared_ptr<thread>(new thread(&PowerManagerServiceHandler::voltage_checker_thread, this));
  }

  void set_voltage(const int32_t id, const int32_t voltage) {
    printf("set_voltage\n");
    for (int i = 0; i < NMB_POWER_SUPPLIES; i++) {
        if (id == supplies[i].id) {
            if (id == 1 && supplies[i].is_active) {
                // send to psu via i2c
                cout << "Setting voltage: " << voltage << " to PSU." << endl;
                power_manager_instance->set_voltage(voltage);
            } else {
                // How to operate different voltage?
                cout << "Ignored due to not having means to change the voltage. Check the id sent." << endl;
            }
            return;
        }
    }
    cout << "Couldn't find power supply with id: " << id << endl;
  }

  int32_t get_bench_temperature() {
    float temp = 0.0f;
    bool avl = fan_manager_instance->get_bench_temp(temp);
    if(avl) {
       return temp*10;
    } else {
       return 0;
    }
  }


  void get_power_supplies(std::vector<PowerSupply> & _return) {
      for (int i = 0; i < NMB_POWER_SUPPLIES; i++) {
          if (supplies[i].is_active) {
              _return.push_back(supplies[i]);
          }
      }
  }

  void voltage_checker_thread()
    {
        while (1)
        {
            //cout << "threat checker" << endl;
            refresh_adc_readings();
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }

};

int main(int argc, char **argv) {
  int port = POWER_MANAGER_PORT;
  ::apache::thrift::stdcxx::shared_ptr<PowerManagerServiceHandler> handler(new PowerManagerServiceHandler());
  ::apache::thrift::stdcxx::shared_ptr<TProcessor> processor(new PowerManagerServiceProcessor(handler));
  ::apache::thrift::stdcxx::shared_ptr<TServerTransport> serverTransport(new TServerSocket(port));
  ::apache::thrift::stdcxx::shared_ptr<TTransportFactory> transportFactory(new TBufferedTransportFactory());
  ::apache::thrift::stdcxx::shared_ptr<TProtocolFactory> protocolFactory(new TBinaryProtocolFactory());

  TSimpleServer server(processor, serverTransport, transportFactory, protocolFactory);

  server.serve();
  return 0;
}

