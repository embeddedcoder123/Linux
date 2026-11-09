namespace cpp peripherals

exception InvalidOperation {
    1: i32 errorcode,
    2: string description
}

enum CAN_Device {
    CAN0,
    CAN1,
    CAN2,
    CAN3
}

struct CAN_Message {
    1: i32 index_no,
    2: i32 msg_id,
    3: string data,
    4: string name,
    5: bool cyclic,
    6: i32 cycletime_ms,
    7: bool is_running
}

enum ClampMode {
    BCP,
    MANUAL
}

enum IoState {
    HIGH,
    LOW,
    NA
}

enum LedState {
    OFF,
    ON,
    f_1Hz,
    f_2Hz
}

struct MayDayStatus {
    1:LedState green,
    2:LedState red
}

struct IO {
    1:i8 io,
    2:i32 id,
    3:IoState status
}

enum MicrophoneType {
    NO_WAVE,
    WAVE
}

struct Microphone {
    1:MicrophoneType type
}

enum SpeakerType {
    RAM,
    BOOSTER
}

struct Speaker {
    1:SpeakerType type
}

enum CAN2BCPState {
    OPEN,
    CLOSE
}

struct CAN2BCP {
    1:CAN2BCPState type
}

struct portUpdateResp {
    1: i16 statusCode,
    2: string payload
}

service PeripheralsService
{
    // DAC
    i32 get_temperature(),
    void set_temperature(1: i32 temp)

    // CAN
    void set_can_name(1:CAN_Device dev, 2:string name),
    string get_can_name(1:CAN_Device dev),
    list<CAN_Message> get_can_messages(1:CAN_Device dev),
    CAN_Message get_can_message(1:CAN_Device dev, 2:i32 number),
    string set_can_message(1:CAN_Device dev, 2:CAN_Message msg),
    bool start_cyclic_sending(1:CAN_Device dev, 2:i32 index_no),
    void stop_cyclic_sending(1:CAN_Device dev, 2:i32 index_no),
    void delete_can_message(1:CAN_Device dev, 2:i32 index_no),

    // SST
    void press_startstop(),

    // CAN SEND
    void can_send(1:i32 can_id, 2:string hexbytes),

    // Clamps
    ClampMode get_clamp_mode(),
    void set_clamp_mode(1:ClampMode cm),

    bool get_clamps_30(),
    bool get_clamps_30b(),
    bool get_clamps_30f(),

    void set_clamp30(1:bool state),
    void set_clamp30b(1:bool state),
    void set_clamp30f(1:bool state),

    //auto eCall
    void start_auto_ecall(),
    void start_cycle_with_signal(1:string signal),
    void stop_auto_ecall(),
    void stop_alive_msg(),
    void start_alive_msg(),

    // Settings
    void save_settings(),
    void load_settings(),
    void reset_settings(),

    // IO exp
    i8 get_io_state(1:i8 io, 2:i8 port),
    bool set_io_state(1:i8 io, 2:i8 port, 3:bool state),
    bool send_pulse(1:i8 io, 2:i8 port, 3:i64 long_msecs),
    string get_all_io_states(),
    bool is_sp25(),
    bool is_ruko(),
    bool is_sec_io(),
    void turnoff_power(),

    // Flaps
    string get_flaps(),
    string set_flaps(1:string payload),

    // PWF
    string get_pwf(),
    bool set_pwf(1:i8 pwf),
    string get_pwf_code(),

    // Testbench legacy interface
    bool is_speaker_muted(),
    bool set_mute_status(),
    string get_all_ports(),
    string get_port(1:i16 id),
    portUpdateResp update_port(1:string update, 2:i16 id),
    Microphone get_microphone(),
    bool set_microphone(1:Microphone mc),
    Speaker get_speaker(),
    void set_speaker(1:Speaker spk),
    MayDayStatus get_mayday(),
    CAN2BCP get_can2bcp(),
    void set_can2bcp(1:CAN2BCP c2b),
    bool press_startstop_from_ui(),
    bool press_startstop_from_pwf_flow(),
    IO get_io(1:i8 exp, 2:i8 id),
    string dump_all_ios(),
    bool set_io(1:i8 exp, 2:i8 id, 3:bool state),
    bool send_io_pulse(1:i8 exp, 2:i8 id, 3:i64 msecs),
    void set_global_clamps(1:bool kl30, 2:bool kl30b, 3:bool kl30f),
    void set_global_clamp_30(1:bool status),
    void set_global_clamp_30b(1:bool status),
    void set_global_clamp_30f(1:bool status),
    void trigger_button(1:i8 id)
}
