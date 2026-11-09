namespace cpp power_manager

struct PowerSupply {
    1: i32 id,
    2: string name,
    3: i32 voltage,  // max 2000
    4: i32 current,  // max 300
    5: bool is_active,
    6: bool isControllable
}

service PowerManagerService {
    // API for other services
    void set_voltage(1:i32 id, 2:i32 voltage),
    i32 get_bench_temperature(),
    list<PowerSupply> get_power_supplies()
}
