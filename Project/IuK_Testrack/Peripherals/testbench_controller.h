#ifndef TBCONTROLLER_H
#define TBCONTROLLER_H

#include "gen-cpp/peripherals_types.h"

#include <iostream>
#include <fstream>
#include <mutex>
#include <string>
#include <bitset>
#include <iomanip>

#include "../../include/json/json.hpp"
#include "../../common/file_driver.h"
#include "ioexpanderlogic.h"
#include "peripherals.h"
#include "MCP2517FD_EXT.h"

#include "virtual_slave.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>

#include <thread>

#include "virtual_slave.h"
#include "virtual_port_abstract.h"

#define NMB_OF_GPIOS     7
#define DISPLAY_MULTI_ID 9
#define DISPLAY_1_ID     26

#ifndef IO_EXPANDER_0
#define IO_EXPANDER_0 0
#endif // IO_EXPANDER_0

#ifndef IO_EXPANDER_1
#define IO_EXPANDER_1 1
#endif // IO_EXPANDER_1

#define EFUSE_SIGNAL_ARRAY_SIZE   8
#define BLINKING_SAMPLING_SIZE    18

#define DEBUG_TB


using namespace std;

namespace ioexpanderlogic {
    class IoExpanderLogic;
}
using namespace ioexpanderlogic;

namespace peripherals_core {
    enum Clamp : short;
    class Peripherals;
}
using namespace ::peripherals_core;

using namespace ::peripherals;
using json = nlohmann::json;

namespace testbench_controller {

    namespace pin {
        const static string STATUS                      = "status";
        const static string PS_ID                       = "powerSupplyId";
        const static string PS_STATUS                   = "powerOn";
        const static string UMESS_STATUS                = "uMessStatus";

        const static string ID                          = "id";
        const static string NAME                        = "name";
        const static string DEVICE_NAME                 = "deviceName";
        const static string EFUSE_VISIBLE               = "eFuseVisible";
        const static string EFUSE                       = "eFuse";
        const static string EFUSE_EDITABLE              = "eFuseEditable";
        const static string CLAMP_SELECTION_AVAILABLE   = "clampSelectionAvailable";
        const static string UMESS_AVAILABLE             = "uMessAvailable";
        const static string SOURCE_SELECTABLE           = "sourceSelectable";
        const static string CLAMP_SELECTION             = "clampSelection";
        const static string DELAY_TIME                  = "delayTime";
    }

    namespace response {
        namespace error {
            const static string ERROR = "error";
            const static string DETAILS = "details";
        }

    }

    namespace clamp {
        const static std::string C_30 = "30";
        const static std::string C_30B = "30b";
    }

    const static string sp21_path = "/IuK/sp21/";

class TestbenchController {
    bool c30 = false;
    bool c30b = false;
    bool c30f = false;

    enum PINS
    {
        MICROPHONE = 9,
        MUTED_STATE = 17,
        SPEAKER = 21,
        BCP_CAN_SELECT = 26
    };

    IO ios[NMB_OF_GPIOS];

    IoExpanderLogic& ioexp_controller_instance;

    // MayDay
    LedState::type greenLedState = LedState::OFF;
    LedState::type redLedState = LedState::OFF;

    bool greenLedSampling[BLINKING_SAMPLING_SIZE];
    bool redLedSampling[BLINKING_SAMPLING_SIZE];

    thread maydayLoop;

    FileDriver port_names_file;
    string port_names_persisted_file = "portnames.json";

    std::vector<std::shared_ptr<vslave::VirtualSlave>> slaves;
    map<uint16_t, uint64_t> const_efuse_list;
    map<uint16_t, uint32_t> delay_list;

    void init_slaves();
    bool add_port(uint16_t id, std::shared_ptr<vport::VirtualPortAbstract>);

    string get_updated_port(uint16_t id);
    ClampMode::type get_clamps_mode();
    bool validate_hex_string(const string & str);
    string check_update_content(json data);
    void assess_blinking_states();
    void mayday_loop();

    bool update_port_ps(uint16_t id, vport::power_sel_t ps);
    bool update_port_umess(uint16_t id, bool umess);
    bool update_port_efuse(uint16_t id, string efuse);
    bool update_clamp_sel(uint16_t id, bool is_30b); 
    bool update_port_device_name(uint16_t id, string name);

    void set_port_delay_and_cable(vport::port_data_t &port_data, uint16_t cable_id);
    void set_port_umess_available(vport::port_data_t &port_data);
    void set_port_source_selectable(vport::port_data_t &port_data);
    std::shared_ptr<vport::VirtualPortAbstract> factory_get_port(vport::port_data_t port_data);

    void initialize_port();
    vector<vport::port_data_t> load_ports();
    json to_json(vector<vport::port_data_t> ports);
    vector<vport::port_data_t> restore_default_port();

    TestbenchController();
    ~TestbenchController() = default;
    TestbenchController(const TestbenchController &) = delete;
    TestbenchController & operator = (const TestbenchController &) = delete;
public:
    static TestbenchController& get_instance();

    void set_clamps_mode_manual(bool status);

    void get_mayday(MayDayStatus& _return);
    void get_speaker(Speaker& _return);
    void set_speaker(const Speaker& spk);
    void get_can2bcp(CAN2BCP& _return);
    void set_can2bcp(const CAN2BCP& c2b);
    bool is_speaker_muted();
    bool set_mute_status();
    void get_all_ports(string& _return);
    void get_port(string& _return, const int16_t id);
    void update_port(portUpdateResp& _return, const std::string& update, const int16_t id);
    void get_io(IO& _return, const int8_t exp, const int8_t id);
    void get_io_live(IO& _return, const int8_t exp, const int8_t id);
    void dump_all_ios(std::string& _return);
    bool set_io(const int8_t exp, const int8_t id, const bool state);
    bool send_io_pulse(const int8_t exp, const int8_t id, const int64_t msecs);
    void get_microphone(Microphone& _return);
    bool set_microphone(const Microphone& mc);
    bool press_startstop_from_pwf_flow();
    bool press_startstop_from_ui();
    bool is_sp25();
    void create_dir(string dir);
    void set_global_clamps(const bool kl30, const bool kl30b, const bool kl30f);
    void set_global_clamp_30(const bool status);
    void set_global_clamp_30b(const bool status);
    void set_global_clamp_30f(const bool status);
    bool get_global_clamp_30();
    bool get_global_clamp_30b();
    bool get_global_clamp_30f();
    bool is_ruko();
};

} // end namespace
#endif
