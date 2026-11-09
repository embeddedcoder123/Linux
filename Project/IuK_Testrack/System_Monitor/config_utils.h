#ifndef CONFIG_UTILS_H
#define CONFIG_UTILS_H

#include <string>
#include <mutex>
#include "../include/rapidxml/rapidxml.hpp"

using namespace std;
using namespace rapidxml;

namespace config_utils
{
    class Config_Utils
    {
        const string port_names_persisted_file = "/IuK/portnames.json";
        const string cable_aliases_persisted_file = "/IuK/cable_aliases.json";
        const string can_names_persisted_file = "/IuK/can_names.json";
        const string can_schedules_persisted_file = "/IuK/can_schedules.json";
        const string ioexp_states_persisted_file = "/IuK/ioexp_states.json";
        const string sysinfo_persisted_file = "/IuK/sysinfo.json";

        mutex import_mutex;
        mutex export_mutex;

        bool parse_cable_aliases(xml_node<>*  cable_aliases_node);
        bool parse_can_names(xml_node<>* can_names_node);
        bool parse_can_schedules(xml_node<>* can_schedules_node);
        bool parse_ioexp_states(xml_node<>* ioexp_states_node);
        bool parse_port_names(xml_node<>* port_names_node);
        bool parse_sysinfo(xml_node<>* sysinfo_node);

        xml_node<>* get_cable_aliases_node(xml_document<> & doc);
        xml_node<>* get_can_names_node(xml_document<> & doc);
        xml_node<>* get_can_schedules_node(xml_document<> & doc);
        xml_node<>* get_ioexp_states_node(xml_document<> & doc);
        xml_node<>* get_port_names_node(xml_document<> & doc);
        xml_node<>* get_system_info_node(xml_document<> & doc);

    public:

        bool import_config(string xml, string & parsing_error);
        string export_config();

        Config_Utils();
        virtual ~Config_Utils() = default;
    };
}
#endif // CONFIG_UTILS_H
