#include "virtual_slave.h"
#include <bitset>
#include <iostream>

vslave::VirtualSlave::~VirtualSlave() {
    bool to_update = false;
    for(auto port : port_vector){
        to_update |= port->set_clamp_mask(false, false, false);
        to_update |= port->set_umess((port->get().id & 0x0F), false);
    }
    if(to_update) {
        std::cout << "Turning off slave with id " << (int)id << std::endl;
        update();
    }
}

void vslave::VirtualSlave::update_heartbeat(uint8_t id, uint8_t flag) {
    if(id == this->id) {
        bool to_update = false;
        for(auto port : port_vector){
            to_update |= port->update_internal(flag & (0x01 << (port->get().id & 0x0F)));
        }
        if(to_update) {
            std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
            update();
        }
    }
}

void vslave::VirtualSlave::update(uint8_t id, uint64_t payload) {
    if(id == this->id) {
        bool to_update = false;
        for(auto port : port_vector){
            to_update |= port->update_internal(payload);
        }
        if(to_update) {
            std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
            update();
        }
    }
}

void vslave::VirtualSlave::update_set_port_ack(uint8_t id, uint8_t flag) {
    if (id == this->id) {
        std::cout << "Slave " << (int)id << " set_port_ack with flag: " << std::bitset<8>(flag) << std::endl;
        if(flag == 0) {
            std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
            update();
        }
    }
}

void vslave::VirtualSlave::update_cable_name(uint8_t id, uint8_t flag, std::string name, uint16_t cable_id) {
    std::cout << __func__ << " cable id " << (int)cable_id << " name: " << name <<  std::endl;
    if(id == this->id) {
        for(auto port : port_vector){
            if(flag & (0x01 << (port->get().id & 0x0F))) {
                port->update_cable_name(name, cable_id);
                if(const_efuse_list.find(cable_id) != const_efuse_list.end()) {
                    port->set_const_efuse(cable_id, const_efuse_list[cable_id]);
                }
                if(delay_list.find(cable_id) != delay_list.end()) {
                    std::cout << "Slave " << (int)id << " port name: " << name << " set delay value: " << (int)delay_list[cable_id] << std::endl;
                    port->set_delay(cable_id, delay_list[cable_id]);
                }
            }
        }
    }
}

void vslave::VirtualSlave::update_efuse(uint64_t payload) {
    bool to_update = false;
    for(auto port : port_vector){
        to_update |= port->update(payload);
    }
    if(to_update) {
        std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
        update();
    }

}

bool vslave::VirtualSlave::add_port(uint16_t id, std::shared_ptr<vport::VirtualPortAbstract> port) {
    bool result = false;
    if(this->id == ((id >> 8) & 0x0f)) {
        for(auto port : port_vector){
            if(port->used_id(id & 0x0f)){
                result = true;
                break;
            }
        }
        if(!result) {
            port_vector.push_back(port);
        }
        result = !result;
    }
    return result;
}

void vslave::VirtualSlave::set_clamp(bool c30, bool c30b, bool c30f) {
    bool to_update = false;
    for(auto port : port_vector){
        to_update |= port->set_clamp_mask(c30, c30b, c30f);
    }
    if(to_update) {
        std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
        update();
    }
}

void vslave::VirtualSlave::clamp_sel_set_30b(uint16_t id, bool set) {
    if(this->id == ((id >> 8) & 0x0f)) {
        for(auto port : port_vector){
            port->clamp_sel_set_30b(id, set);
        }
    }
}

bool vslave::VirtualSlave::set_power_supply(uint16_t id, vport::power_sel_t ps){
    bool to_update = false;
    if(this->id == ((id >> 8) & 0x0f)) {
        for(auto port : port_vector){
            to_update |= port->set_power_supply((id & 0x0f), ps);
        }
    }
    if(to_update) {
        std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
        update();
    }
    return to_update;
}

bool vslave::VirtualSlave::set_efuse(uint16_t id, uint64_t efuse){
    if(this->id == ((id >> 8) & 0x0f)) {
        bool to_update = false;
        for(auto port : port_vector){
            to_update |= port->set_efuse((id & 0x0f), efuse);
        }
        if(to_update) {
            std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
            update();
        }
    }
    return true;
}

bool vslave::VirtualSlave::set_device_name(uint16_t id, std::string name){
    if(this->id == ((id >> 8) & 0x0f)) {
        for(auto port : port_vector){
            port->set_device_name((id & 0x0f), name);
        }
    }
    return true;
}

bool vslave::VirtualSlave::set_umess(uint16_t id, bool umess) {
    bool to_update = false;
    if(this->id == ((id >> 8) & 0x0f)) {
        for(auto port : port_vector){
            to_update |= port->set_umess((id & 0x0f), umess);
        }
    }
    if(to_update) {
        std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
        update();
    }
    return to_update;
}

std::vector<vport::port_data_t> vslave::VirtualSlave::get_ports() {
    std::vector<vport::port_data_t> list;
    for(auto port : port_vector){
	    vport::port_data_t port_data = port->get();
        list.push_back(port_data);
    }
    return list;
}

bool vslave::VirtualSlave::get_port(uint16_t id, vport::port_data_t &port) {
    bool found = false;
    if(this->id == ((id >> 8) & 0x0f)) {
        for(auto elem : port_vector){
            if(elem->get(id, port)) {
                found = true;
                break;
            }
        }
    }
    return found;
}

void vslave::VirtualSlave::set_manual(bool status) {
    bool to_update = false;
    for(auto elem : port_vector){
        to_update |= elem->set_mamual_mode(status);
    }
    if(to_update) {
        std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
        update();
    }
}

bool vslave::VirtualSlave::get_subnets(uint16_t id, uint64_t &assign, uint64_t &available) {
    bool result = false;
    if (this->id == ((id >> 8) & 0x0f)) {
        for(auto elem : port_vector){
            if(elem->get_subnets(id, assign, available)) {
                result = true;
                break;
            }
        }
    }
    return result;
}

void vslave::VirtualSlave::update() {
    uint8_t data[8] = {0};
    uint8_t port_map = 0;
    for(auto elem : port_vector){
        if(elem->is_connected()) {
            port_map |= (0x01 << (elem->get().id & 0x0F)) & 0xFF;
            data[elem->get().id & 0x0F] = elem->get_raw_data();
        }
    }
    std::cout << __func__ << "[DEBUG] Slave " << (int)this->id << " map: " << std::bitset<8>(port_map) << std::endl;
    std::cout << std::dec << (int)data[0] << " " << (int)data[1] << " " << (int)data[2] << " " << (int)data[3] << " " << (int)data[4] << " " << (int)data[5] << " " << (int)data[6] << " " << (int)data[7] << " " << std::endl;
    if(port_map){
        internal_can.set_port_data_async(this->id, port_map, data);
    }
}

void vslave::VirtualSlave::update_loop() {
    bool to_update = false;
    while(true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        for(auto elem : port_vector){
            to_update |= elem->update_delay();
        }
        if(to_update) {
            std::cout << __func__ << " Slave " << (int)id << " updateing!" << std::endl;
            update();
            to_update = false;
        }
    }
}

bool vslave::VirtualSlave::is_ruko() {
    bool result = false;
    for(auto elem : port_vector) {
        result |= elem->is_ruko();
    }
    return result;
}
