#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include "exec.h"
#include "config_utils.h"

#include "../include/rapidxml/rapidxml_print.hpp"
#include "../include/json/json.hpp"

#define DEBUG_CONFIG_UTILS

using namespace std;
using namespace common;
using namespace rapidxml;
using json = nlohmann::json;

namespace config_utils
{
    Config_Utils::Config_Utils()
    {

    }

    bool Config_Utils::parse_cable_aliases(xml_node<>*  cable_aliases_node)
    {
        /*
        <cable_aliases>
            <cable>
                <id>71</id>
                <alias>"BCP"</alias>
            </cable>
        </cable_aliases>
        */
        if (cable_aliases_node == nullptr)
        {
            return false;
        }
        try
        {
            ofstream ofs;
            ofs.open(cable_aliases_persisted_file, std::ofstream::out | std::ofstream::trunc);

            xml_node<> *cur_node = cable_aliases_node->first_node();
            if (!cur_node)
            {
                cout << "Cable aliases parsed is empty." << endl;
                ofs << "[]";
            }
            else
            {
                json elems;
                while (cur_node)
                {
                    xml_node<> *elem = cur_node->first_node();
                    json json_elem;

                    while(elem)
                    {
#ifdef DEBUG_CONFIG_UTILS
                        cout << "[SYSMON] Cable alias node: (" << elem->name() << "," << elem->value() << ")" << endl;
#endif
                        if (strcmp(elem->name(),"id") == 0)
                        {
                            int32_t value = atol(elem->value());
                            json_elem["id"] = value;
                        }
                        else
                        {
                            json_elem[elem->name()] = elem->value();
                        }

                        elem = elem->next_sibling();
                    }
                    elems.push_back(json_elem);
                    cur_node = cur_node->next_sibling();
                }
                string foutput = elems.dump(4);
                cout << "New persisted content: " << endl << foutput << endl;
                ofs << foutput;
            }
            ofs.close();
        } catch (...) {
            cout << "Error while persisting new cable aliases data entries." << endl;
            return false;
        }
        return true;
    }

    bool Config_Utils::parse_can_names(xml_node<>* can_names_node)
    {
        /*
        <can_names>
            <can>
                <id>0</id>
                <name>"IuK-CAN"</name>
            </can>
        </can_names>
        */
        if (can_names_node == nullptr)
        {
            return false;
        }
        try
        {
            ofstream ofs;
            ofs.open(can_names_persisted_file, std::ofstream::out | std::ofstream::trunc);

            xml_node<> *cur_node = can_names_node->first_node();
            if (!cur_node)
            {
                cout << "CAN names parsed is empty." << endl;
                ofs << "[]";
            }
            else
            {
                json elems;
                while (cur_node)
                {
                    xml_node<> *elem = cur_node->first_node();
                    json json_elem;

                    while(elem)
                    {
#ifdef DEBUG_CONFIG_UTILS
                        cout << "[SYSMON] CAN name node: (" << elem->name() << "," << elem->value() << ")" << endl;
#endif
                        if (strcmp(elem->name(),"id") == 0)
                        {
                            int32_t value = atol(elem->value());
                            json_elem["id"] = value;
                        }
                        else
                        {
                            json_elem[elem->name()] = elem->value();
                        }

                        elem = elem->next_sibling();
                    }
                    elems.push_back(json_elem);
                    cur_node = cur_node->next_sibling();
                }
                string foutput = elems.dump(4);
                cout << "New persisted content: " << endl << foutput << endl;
                ofs << foutput;
            }
            ofs.close();
        } catch (...) {
            cout << "Error while persisting new CAN names data entries." << endl;
            return false;
        }
        return true;
    }

    bool Config_Utils::parse_can_schedules(xml_node<>* can_schedules_node)
    {
        /*
        <can_schedules>
            <message>
                <can_device>2</can_device>
                <can_id>51</can_id>
                <cycletime_ms>0</cycletime_ms>
                <cyclic>false</cyclic>
                <data>"beeF"</data>
                <is_running>false</is_running>
                <message_id>108</message_id>
                <name>"CAN2_test"</name>
            </message>
        </can_schedules>
        */
        if (can_schedules_node == nullptr)
        {
            return false;
        }
        try
        {
            ofstream ofs;
            ofs.open(can_schedules_persisted_file, std::ofstream::out | std::ofstream::trunc);

            xml_node<> *cur_node = can_schedules_node->first_node();
            if (!cur_node)
            {
                cout << "CAN schedules parsed is empty." << endl;
                ofs << "[]";
            }
            else
            {
                json elems;
                while (cur_node)
                {
                    xml_node<> *elem = cur_node->first_node();
                    json json_elem;

                    while(elem)
                    {
#ifdef DEBUG_CONFIG_UTILS
                        cout << "[SYSMON] CAN schedule node: (" << elem->name() << "," << elem->value() << ")" << endl;
#endif
                        if ((strcmp(elem->name(),"can_id") == 0)
                            || (strcmp(elem->name(),"can_device") == 0)
                            || (strcmp(elem->name(),"cycletime_ms") == 0)
                            || (strcmp(elem->name(),"message_id") == 0))
                        {
                            int32_t value = atol(elem->value());
                            json_elem[elem->name()] = value;
                        }
                        else if ((strcmp(elem->name(),"cyclic") == 0)
                            || (strcmp(elem->name(),"is_running") == 0))
                        {
                            string value = elem->value();
                            json_elem[elem->name()] = (value.compare("true") == 0) ? true : false;
                        }
                        else
                        {
                            json_elem[elem->name()] = elem->value();
                        }

                        elem = elem->next_sibling();
                    }
                    elems.push_back(json_elem);
                    cur_node = cur_node->next_sibling();
                }
                string foutput = elems.dump(4);
                cout << "New persisted content: " << endl << foutput << endl;
                ofs << foutput;
            }
            ofs.close();
        } catch (...) {
            cout << "Error while persisting new CAN schedules data entries." << endl;
            return false;
        }
        return true;
    }

    bool Config_Utils::parse_ioexp_states(xml_node<>* ioexp_states_node)
    {
        /*
        <ioexp_states>
            <io>
                <id>4</id>
                <state>false</state>
            </io>
        </ioexp_states>
        */
        if (ioexp_states_node == nullptr)
        {
            return false;
        }
        try
        {
            ofstream ofs;
            ofs.open(ioexp_states_persisted_file, std::ofstream::out | std::ofstream::trunc);

            xml_node<> *cur_node = ioexp_states_node->first_node();
            if (!cur_node)
            {
                cout << "IO Expander data parsed is empty." << endl;
                ofs << "[]";
            }
            else
            {
                json elems;
                while (cur_node)
                {
                    xml_node<> *elem = cur_node->first_node();
                    json json_elem;

                    while(elem)
                    {
#ifdef DEBUG_CONFIG_UTILS
                        cout << "[SYSMON] ioexp node: (" << elem->name() << "," << elem->value() << ")" << endl;
#endif
                        if (strcmp(elem->name(),"state") == 0)
                        {
                            string value = elem->value();
                            json_elem["state"] = (value.compare("true") == 0) ? true : false;
                        }
                        else if (strcmp(elem->name(),"id") == 0)
                        {
                            int32_t value = atol(elem->value());
                            json_elem["id"] = value;
                        }
                        else
                        {
                            json_elem[elem->name()] = elem->value();
                        }

                        elem = elem->next_sibling();
                    }
                    elems.push_back(json_elem);
                    cur_node = cur_node->next_sibling();
                }
                string foutput = elems.dump(4);
                cout << "New persisted content: " << endl << foutput << endl;
                ofs << foutput;
            }
            ofs.close();
        } catch (...) {
            cout << "Error while persisting new I/O expander data entries." << endl;
            return false;
        }
        return true;
    }

    bool Config_Utils::parse_port_names(xml_node<>* port_names_node)
    {
        /*
        <port_names>
            <port>
                <device_name>"---"</device_name>
                <name>"78pol"</name>
                <port_idx>0</port_idx>
                <slave_id>2</slave_id>
            </port>
        </port_names>
        */
        if (port_names_node == nullptr)
        {
            return false;
        }
                try
        {
            ofstream ofs;
            ofs.open(port_names_persisted_file, std::ofstream::out | std::ofstream::trunc);

            xml_node<> *cur_node = port_names_node->first_node();
            if (!cur_node)
            {
                cout << "Port names parsed is empty." << endl;
                ofs << "[]";
            }
            else
            {
                json elems;
                while (cur_node)
                {
                    xml_node<> *elem = cur_node->first_node();
                    json json_elem;

                    while(elem)
                    {
#ifdef DEBUG_CONFIG_UTILS
                        cout << "[SYSMON] Port name node: (" << elem->name() << "," << elem->value() << ")" << endl;
#endif
                        if ((strcmp(elem->name(),"port_idx") == 0)
                            || (strcmp(elem->name(),"slave_id") == 0))
                        {
                            int32_t value = atol(elem->value());
                            json_elem[elem->name()] = value;
                        }
                        else
                        {
                            json_elem[elem->name()] = elem->value();
                        }

                        elem = elem->next_sibling();
                    }
                    elems.push_back(json_elem);
                    cur_node = cur_node->next_sibling();
                }
                string foutput = elems.dump(4);
                cout << "New persisted content: " << endl << foutput << endl;
                ofs << foutput;
            }
            ofs.close();
        } catch (...) {
            cout << "Error while persisting new port names entries." << endl;
            return false;
        }
        return true;
    }

    bool Config_Utils::parse_sysinfo(xml_node<>* sysinfo_node)
    {
        /*
        <sysinfo>
            <info>
                <name>"Git Revision"</name>
                <value>"4b8f0330a5b4b3923017b50b755725945a3e92a5"</value>
                <visible>false</visible>
            </info>
        </sysinfo>
        */
        if (sysinfo_node == nullptr)
        {
            return false;
        }
        try
        {
            ofstream ofs;
            ofs.open(sysinfo_persisted_file, std::ofstream::out | std::ofstream::trunc);

            xml_node<> *cur_node = sysinfo_node->first_node();
            if (!cur_node)
            {
                cout << "Sysinfo parsed is empty." << endl;
                ofs << "[]";
            }
            else
            {
                json elems;
                while (cur_node)
                {
                    xml_node<> *elem = cur_node->first_node();
                    json json_elem;

                    while(elem)
                    {
#ifdef DEBUG_CONFIG_UTILS
                        cout << "[SYSMON] info node: (" << elem->name() << "," << elem->value() << ")" << endl;
#endif
                        if (strcmp(elem->name(),"visible") == 0)
                        {
                            string value = elem->value();
                            json_elem["visible"] = (value.compare("true") == 0) ? true : false;
                        }
                        else
                        {
                            json_elem[elem->name()] = elem->value();
                        }

                        elem = elem->next_sibling();
                    }
                    elems.push_back(json_elem);
                    cur_node = cur_node->next_sibling();
                }
                string foutput = elems.dump(4);
                cout << "New persisted content: " << endl << foutput << endl;
                ofs << foutput;
            }
            ofs.close();
        } catch (...) {
            cout << "Error while persisting new System info entries." << endl;
            return false;
        }
        return true;
    }

    bool Config_Utils::import_config(string xml, string & parsing_error)
    {
        try
        {
            xml_document<> doc;    // character type defaults to char
            vector<char> buffer(xml.begin(), xml.end());
            buffer.push_back('\0');
            doc.parse<0>(&buffer[0]);    // 0 means default parse flags

            //get the root node
            xml_node<>* root_node = doc.first_node("iuk_config");
            if(root_node == 0)
            {
                parsing_error = "Couldn't find iuk_config node";
                return false;
            }

            // Cable Aliases section
            xml_node<>* cable_aliases_node = root_node->first_node("cable_aliases");
            parse_cable_aliases(cable_aliases_node);

            // Can Names section
            xml_node<>* can_names_node = root_node->first_node("can_names");
            parse_can_names(can_names_node);

            // Can Schedules
            xml_node<>* can_schedules_node = root_node->first_node("can_schedules");
            parse_can_schedules(can_schedules_node);

            // IO Exp States section
            xml_node<>* ioexp_states_node = root_node->first_node("ioexp_states");
            parse_ioexp_states(ioexp_states_node);

            // Port Names section
            xml_node<>* port_names_node = root_node->first_node("port_names");
            parse_port_names(port_names_node);

            // System Info section
            xml_node<>* sysinfo_node = root_node->first_node("sysinfo");
            parse_sysinfo(sysinfo_node);

        }
        catch(const parse_error & e)
        {
            parsing_error = string(e.what());
            return false;
        }
        return true;
    }

    xml_node<>* Config_Utils::get_cable_aliases_node(xml_document<> & doc)
    {
        xml_node<> * cable_aliases = doc.allocate_node(node_element, "cable_aliases");

        try {
            ifstream ifs;
            ifs.open(cable_aliases_persisted_file, ifstream::in);
            if(ifs.fail())
            {
                cout << "No persisted cable aliases file found." << endl;
            }
            else
            {
                string filecontent = "";
                while (ifs.good()) {
                    auto c = ifs.get();
                    if (c == -1) {
                        break;
                    }
                    filecontent.push_back(c);
                }
                ifs.close();

                json namesraw = json::parse(filecontent);
                for(auto &elem : namesraw)
                {
                    xml_node<> * cable = doc.allocate_node(node_element, "cable");

                    uint16_t cable_id = elem["cable_id"].get<int>();
                    string cable_alias = elem["cable_alias"].get<string>();

                    string id_str = to_string((int)cable_id);

                    xml_node<> * id = doc.allocate_node(node_element, "id");
                    id->value(doc.allocate_string(id_str.c_str()));
                    cable->append_node(id);

                    xml_node<> * alias = doc.allocate_node(node_element, "alias");
                    alias->value(doc.allocate_string(cable_alias.c_str()));
                    cable->append_node(alias);

                    cable_aliases->append_node(cable);
                }
            }
        } catch(exception &e){
            cout << "Exception at cable aliases: " << e.what() << endl;
        }

        return cable_aliases;
    }

    xml_node<>* Config_Utils::get_can_names_node(xml_document<> & doc)
    {
        xml_node<> * can_names = doc.allocate_node(node_element, "can_names");

        try {
            ifstream ifs;
            ifs.open(can_names_persisted_file, ifstream::in);
            if(ifs.fail())
            {
                cout << "No persisted can names file found." << endl;
            }
            else
            {
                string filecontent = "";
                while (ifs.good()) {
                    auto c = ifs.get();
                    if (c == -1) {
                        break;
                    }
                    filecontent.push_back(c);
                }
                ifs.close();

                json namesraw = json::parse(filecontent);
                for(auto &elem : namesraw)
                {
                    xml_node<> * can = doc.allocate_node(node_element, "can");

                    uint16_t can_id = elem["can_id"].get<int>();
                    string can_name = elem["name"].get<string>();

                    string id_str = to_string((int)can_id);

                    xml_node<> * id = doc.allocate_node(node_element, "id");
                    id->value(doc.allocate_string(id_str.c_str()));
                    can->append_node(id);

                    xml_node<> * name = doc.allocate_node(node_element, "name");
                    name->value(doc.allocate_string(can_name.c_str()));
                    can->append_node(name);

                    can_names->append_node(can);
                }
            }
        } catch(exception &e){
            cout << "Exception at can names: " << e.what() << endl;
        }

        return can_names;
    }

    xml_node<>* Config_Utils::get_can_schedules_node(xml_document<> & doc)
    {
        xml_node<>* can_schedules = doc.allocate_node(node_element, "can_schedules");

        try {
            ifstream ifs;
            ifs.open(can_schedules_persisted_file, ifstream::in);
            if(ifs.fail())
            {
                cout << "No persisted can schedules file found." << endl;
            }
            else
            {
                string filecontent = "";
                while (ifs.good()) {
                    auto c = ifs.get();
                    if (c == -1) {
                        break;
                    }
                    filecontent.push_back(c);
                }
                ifs.close();

                json namesraw = json::parse(filecontent);
                for(auto &elem : namesraw)
                {
                    xml_node<> * message = doc.allocate_node(node_element, "message");

                    int can_device = elem["can_device"].get<int>();
                    int32_t message_id = elem["message_id"].get<int>();
                    int32_t can_id = elem["can_id"].get<int>();
                    string name = elem["name"].get<string>();
                    string data = elem["data"].get<string>();
                    bool cyclic = elem["cyclic"].get<bool>();
                    int32_t cycletime_ms = elem["cycletime_ms"].get<int>();
                    bool is_running = elem["is_running"].get<bool>();

                    string is_running_str = is_running ? "true" : "false";
                    string cyclic_str = cyclic ? "true" : "false";

                    xml_node<> * can_device_node = doc.allocate_node(node_element, "can_device");
                    can_device_node->value(doc.allocate_string(to_string(can_device).c_str()));
                    message->append_node(can_device_node);

                    xml_node<> * message_id_node = doc.allocate_node(node_element, "message_id");
                    message_id_node->value(doc.allocate_string(to_string(message_id).c_str()));
                    message->append_node(message_id_node);

                    xml_node<> * can_id_node = doc.allocate_node(node_element, "can_id");
                    can_id_node->value(doc.allocate_string(to_string(can_id).c_str()));
                    message->append_node(can_id_node);

                    xml_node<> * name_node = doc.allocate_node(node_element, "name");
                    name_node->value(doc.allocate_string(name.c_str()));
                    message->append_node(name_node);

                    xml_node<> * data_node = doc.allocate_node(node_element, "data");
                    data_node->value(doc.allocate_string(data.c_str()));
                    message->append_node(data_node);

                    xml_node<> * cyclic_node = doc.allocate_node(node_element, "cyclic");
                    cyclic_node->value(doc.allocate_string(cyclic_str.c_str()));
                    message->append_node(cyclic_node);

                    xml_node<> * cycletime_ms_node = doc.allocate_node(node_element, "cycletime_ms");
                    cycletime_ms_node->value(doc.allocate_string(to_string(cycletime_ms).c_str()));
                    message->append_node(cycletime_ms_node);

                    xml_node<> * is_running_node = doc.allocate_node(node_element, "is_running");
                    is_running_node->value(doc.allocate_string(is_running_str.c_str()));
                    message->append_node(is_running_node);

                    can_schedules->append_node(message);
                }
            }
        } catch(exception &e){
            cout << "Exception at can schedules: " << e.what() << endl;
        }

        return can_schedules;
    }

    xml_node<>* Config_Utils::get_ioexp_states_node(xml_document<> & doc)
    {
        xml_node<> * ioexp_states = doc.allocate_node(node_element, "ioexp_states");

        try {
            ifstream ifs;
            ifs.open(ioexp_states_persisted_file, ifstream::in);
            if(ifs.fail())
            {
                cout << "No persisted I/O expander states file found." << endl;
            }
            else
            {
                string filecontent = "";
                while (ifs.good()) {
                    auto c = ifs.get();
                    if (c == -1) {
                        break;
                    }
                    filecontent.push_back(c);
                }
                ifs.close();

                json namesraw = json::parse(filecontent);
                for(auto &elem : namesraw)
                {
                    xml_node<> * io = doc.allocate_node(node_element, "io");

                    uint32_t id = elem["id"].get<int>();
                    bool state = elem["state"].get<bool>();
                    string state_str = state ? "true" : "false";

                    string id_str = to_string(id);

                    xml_node<> * id_node = doc.allocate_node(node_element, "id");
                    id_node->value(doc.allocate_string(id_str.c_str()));
                    io->append_node(id_node);

                    xml_node<> * state_node = doc.allocate_node(node_element, "state");
                    state_node->value(doc.allocate_string(state_str.c_str()));
                    io->append_node(state_node);

                    ioexp_states->append_node(io);
                }
            }
        } catch(exception &e){
            cout << "Exception at ioexp: " << e.what() << endl;
        }

        return ioexp_states;
    }

    xml_node<>* Config_Utils::get_port_names_node(xml_document<> & doc)
    {
        xml_node<> * port_names = doc.allocate_node(node_element, "port_names");

        try {
            ifstream ifs;
            ifs.open(port_names_persisted_file, ifstream::in);
            if(ifs.fail())
            {
                cout << "No persisted port names file found." << endl;
            }
            else
            {
                string filecontent = "";
                while (ifs.good()) {
                    auto c = ifs.get();
                    if (c == -1) {
                        break;
                    }
                    filecontent.push_back(c);
                }
                ifs.close();

                json namesraw = json::parse(filecontent);
                for(auto &elem : namesraw)
                {
                    xml_node<> * port = doc.allocate_node(node_element, "port");

                    string name = elem["name"].get<string>();
                    string device_name = elem["device_name"].get<string>();
                    int32_t port_idx = elem["port_idx"].get<int>();
                    int32_t slave_id = elem["slave_id"].get<int>();

                    xml_node<> * name_node = doc.allocate_node(node_element, "name");
                    name_node->value(doc.allocate_string(name.c_str()));
                    port->append_node(name_node);

                    xml_node<> * device_name_node = doc.allocate_node(node_element, "device_name");
                    device_name_node->value(doc.allocate_string(device_name.c_str()));
                    port->append_node(device_name_node);

                    xml_node<> * port_idx_node = doc.allocate_node(node_element, "port_idx");
                    port_idx_node->value(doc.allocate_string(to_string(port_idx).c_str()));
                    port->append_node(port_idx_node);

                    xml_node<> * slave_id_node = doc.allocate_node(node_element, "slave_id");
                    slave_id_node->value(doc.allocate_string(to_string(slave_id).c_str()));
                    port->append_node(slave_id_node);

                    port_names->append_node(port);
                }
            }
        } catch(exception &e){
            cout << "Exception at port names: " << e.what() << endl;
        }

        return port_names;
    }

    xml_node<>* Config_Utils::get_system_info_node(xml_document<> & doc)
    {
        xml_node<> * sysinfo = doc.allocate_node(node_element, "sysinfo");

        try {
            ifstream ifs;
            ifs.open(sysinfo_persisted_file, ifstream::in);
            if(ifs.fail())
            {
                cout << "No persisted system info file found." << endl;
            }
            else
            {
                string filecontent = "";
                while (ifs.good()) {
                    auto c = ifs.get();
                    if (c == -1) {
                        break;
                    }
                    filecontent.push_back(c);
                }
                ifs.close();

                json namesraw = json::parse(filecontent);
                for(auto &elem : namesraw)
                {
                    xml_node<> * info = doc.allocate_node(node_element, "info");

                    string name = elem["name"].get<string>();
                    string value = elem["value"].get<string>();
                    bool visible = elem["visible"].get<bool>();
                    string visible_str = visible ? "true" : "false";

                    xml_node<> * name_node = doc.allocate_node(node_element, "name");
                    name_node->value(doc.allocate_string(name.c_str()));
                    info->append_node(name_node);

                    xml_node<> * value_node = doc.allocate_node(node_element, "value");
                    value_node->value(doc.allocate_string(value.c_str()));
                    info->append_node(value_node);

                    xml_node<> * visible_node = doc.allocate_node(node_element, "visible");
                    visible_node->value(doc.allocate_string(visible_str.c_str()));
                    info->append_node(visible_node);

                    sysinfo->append_node(info);
                }
            }
        } catch(exception &e){
            cout << "Exception at sysinfo: " << e.what() << endl;
        }

        return sysinfo;
    }

    string Config_Utils::export_config()
    {
        xml_document<> doc;
        xml_node<>* decl = doc.allocate_node(node_declaration);

        decl->append_attribute(doc.allocate_attribute("version", "1.0"));
        decl->append_attribute(doc.allocate_attribute("encoding", "utf-8"));
        doc.append_node(decl);

        xml_node<> *root = doc.allocate_node(node_element, "iuk_config");

        root->append_node(get_cable_aliases_node(doc));
        root->append_node(get_can_names_node(doc));
        root->append_node(get_can_schedules_node(doc));
        root->append_node(get_ioexp_states_node(doc));
        root->append_node(get_port_names_node(doc));
        root->append_node(get_system_info_node(doc));

        doc.append_node(root);

        string s;
        print(std::back_inserter(s), doc, 0);

        doc.clear();

        return s;
    }

}
