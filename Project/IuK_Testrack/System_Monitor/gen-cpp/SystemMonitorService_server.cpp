#include "SystemMonitorService.h"
#include <memory>
#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/server/TSimpleServer.h>
#include <thrift/transport/TServerSocket.h>
#include <thrift/transport/TBufferTransports.h>

#include "../common/services_ports.h"

#include "../sysmon.h"

using namespace ::apache::thrift;
using namespace ::apache::thrift::protocol;
using namespace ::apache::thrift::transport;
using namespace ::apache::thrift::server;

using namespace  ::sysmon;

class SystemMonitorServiceHandler : virtual public SystemMonitorServiceIf {
    Sysmon& monitor;
 public:
  SystemMonitorServiceHandler() : monitor(Sysmon::get_instance())
  {
  }

  void reboot() {
    printf("reboot\n");
    monitor.reboot();
  }

  void shutdown() {
    printf("shutdown\n");
    monitor.shutdown();
  }

  void factory_reset() {
    printf("factory_reset\n");
    monitor.factory_reset();
  }

  void get_system_info_json(string& _return) {
    //printf("get_system_info_json\n");
    _return = monitor.get_system_info_json();
  }

  void export_config_xml(std::string& _return) {
    printf("export_config_xml\n");
    _return = monitor.export_config();
  }

  void get_custom_text(std::string& _return) {
    printf("get_custom_text\n");
    _return = monitor.get_custom_text();
  }

  void put_custom_text(responseType& _return, const std::string& newText) {
    printf("put_custom_text\n");
    _return =  monitor.put_custom_text(newText);
  }

  void import_config_xml(const std::string& content) {
    printf("import_config_xml\n");
    string error = "";
    if (monitor.import_config(content, error))
    {
        InvalidOperation e;
        e.errorcode = -1;
        e.description = error;
        throw e;
    }
  }

};

int main(int argc, char **argv) {
  int port = SYSTEM_MONITOR_PORT;
  ::apache::thrift::stdcxx::shared_ptr<SystemMonitorServiceHandler> handler(new SystemMonitorServiceHandler());
  ::apache::thrift::stdcxx::shared_ptr<TProcessor> processor(new SystemMonitorServiceProcessor(handler));
  ::apache::thrift::stdcxx::shared_ptr<TServerTransport> serverTransport(new TServerSocket(port));
  ::apache::thrift::stdcxx::shared_ptr<TTransportFactory> transportFactory(new TBufferedTransportFactory());
  ::apache::thrift::stdcxx::shared_ptr<TProtocolFactory> protocolFactory(new TBinaryProtocolFactory());

  TSimpleServer server(processor, serverTransport, transportFactory, protocolFactory);
  server.serve();
  return 0;
}

