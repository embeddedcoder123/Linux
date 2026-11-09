namespace cpp sysmon

exception InvalidOperation {
    1: i32 errorcode,
    2: string description
}

struct responseType {
    1: i16 statusCode,
    2: string payload
}

service SystemMonitorService
{
    // API for remaining services
    void reboot(),
    void shutdown(),
    void factory_reset(),
    string get_system_info_json(),
    string get_custom_text(),
    responseType put_custom_text(1:string newText),
    string export_config_xml(),
    void import_config_xml(1:string content) throws (1:InvalidOperation ouch)
}
