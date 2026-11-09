#include "observed_can_abstract.h"

void observedcan::ObservedCanAbstract::add_observer(std::shared_ptr<vslave::VirtualSlave> slave) {
std::cout << __func__ << " [" << __func__ << "] adding slave!" << std::endl;
    observers.push_back(slave);
}

void observedcan::ObservedCanAbstract::observers_update(struct canfd_frame frame) {
    if(frame.len < 10) {
        std::cout << "[" << __func__ << " frame payload] invalid frame length: " << (int)frame.len << std::endl;
        return;
    }
    uint64_t payload = 0;
    for(int i = 0; i < 8; ++i) {
        payload |= ((uint64_t)frame.data[i + 2] << (56 - (8 * i)));
    }
    std::cout << "[" << __func__ << " frame payload] " << std::hex << (unsigned long long)payload << std::dec << std::endl;
    for(auto slave : observers) {
        slave->update((frame.can_id & 0x0F), payload);
    }
}
void observedcan::ObservedCanAbstract::observers_update_set_port_ack(uint8_t id, uint8_t mask) {
    for(auto slave : observers) {
        slave->update_set_port_ack(id, mask);
    }
}

void observedcan::ObservedCanAbstract::observers_update_hb(struct canfd_frame frame) {
    for(auto slave : observers) {
        slave->update_heartbeat((frame.can_id & 0x0F), frame.data[8]);
    }
}

void observedcan::ObservedCanAbstract::observers_update_cable_name(uint8_t slave_id, uint8_t flag, std::string name, uint16_t cable_id) {
    for(auto slave : observers) {
        slave->update_cable_name(slave_id, flag, name, cable_id);
    }
}

void observedcan::ObservedCanAbstract::observers_update_efuse(uint8_t *frame, uint8_t size) {
    uint64_t payload = 0;
    for(int i = 0; i < size; ++i) {
        payload |= ((uint64_t)frame[i] << (56 - (8 * i)));
    }
    std::cout << __func__ << " [DEBUG] efuse value: " << std::hex << (long long)payload << std::dec << std::endl;
    for(auto slave : observers) {
        slave->update_efuse(payload);
    }
}
