#ifndef IOEXPANDERLOGIC_H
#define IOEXPANDERLOGIC_H

#include <vector>
#include "MAX7300.h"
#include "../common/file_driver.h"

#include "../../include/json/json.hpp"
using json = nlohmann::json;

using namespace std;

namespace ioexpanderlogic {

class IoExpanderLogic {

    vector<shared_ptr<max7300::MAX7300>> driver_vector;

    FileDriver settings;

    bool is_io28_locked = false;

    mutex ioexp_mutex;

    thread valid_thread;
    bool check_permissions(int8_t io, int8_t id);
    void valid_loop();
    bool validate_flaps_settings(json & data, string payload);
    int8_t get_flaps_idx(const string key);
    void create_dir(string dir);

    IoExpanderLogic();
    ~IoExpanderLogic() = default;
    IoExpanderLogic(const IoExpanderLogic &) = delete;
    IoExpanderLogic & operator = (const IoExpanderLogic &) = delete;

public:

    static IoExpanderLogic& get_instance();

    bool get_logical_io_state(int8_t io, int8_t id);
    // bool get_logical_io_state_live(int8_t io, int8_t id);
    bool set_logical_io_state(int8_t io, int8_t id, bool state);
    bool send_pulse(int8_t io, int8_t id, int64_t long_msecs);
    void reset_all_slaves();

    string get_all_io_states();

    string get_flaps();
    string set_flaps(string payload);

    void turnoff_power();

    bool is_sp25();
    bool is_sec_io();

    void lock_io28(bool lock);

    void load_settings();
    void save_settings();
    void reset_settings();
};

} // namespace

#endif // IOEXPANDERLOGIC_H
