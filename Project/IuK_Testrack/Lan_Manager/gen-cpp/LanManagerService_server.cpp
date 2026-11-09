#include "LanManagerService.h"
#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/server/TSimpleServer.h>
#include <thrift/transport/TServerSocket.h>
#include <thrift/transport/TBufferTransports.h>

#include "../lan_manager.h"

using namespace ::apache::thrift;
using namespace ::apache::thrift::protocol;
using namespace ::apache::thrift::transport;
using namespace ::apache::thrift::server;

using namespace  ::lan_manager;
using namespace std;

class LanManagerServiceHandler : virtual public LanManagerServiceIf {
 public:
  shared_ptr<Lan_Manager> lan_manager_instance;

  LanManagerServiceHandler() {
      lan_manager_instance = make_shared<Lan_Manager>();
  }
};

int main(int argc, char **argv) {
  int port = LAN_MANAGER_PORT;
  ::apache::thrift::stdcxx::shared_ptr<LanManagerServiceHandler> handler(new LanManagerServiceHandler());
  ::apache::thrift::stdcxx::shared_ptr<TProcessor> processor(new LanManagerServiceProcessor(handler));
  ::apache::thrift::stdcxx::shared_ptr<TServerTransport> serverTransport(new TServerSocket(port));
  ::apache::thrift::stdcxx::shared_ptr<TTransportFactory> transportFactory(new TBufferedTransportFactory());
  ::apache::thrift::stdcxx::shared_ptr<TProtocolFactory> protocolFactory(new TBinaryProtocolFactory());

  thread t1(&Lan_Manager::start, handler->lan_manager_instance.get());

  TSimpleServer server(processor, serverTransport, transportFactory, protocolFactory);
  server.serve();
  t1.join();
  return 0;
}

