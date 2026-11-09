#include "LinSnifferService.h"
#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/server/TSimpleServer.h>
#include <thrift/transport/TServerSocket.h>
#include <thrift/transport/TBufferTransports.h>

#include "../common/services_ports.h"
#include "../lin_sniffer.h"


using namespace ::apache::thrift;
using namespace ::apache::thrift::protocol;
using namespace ::apache::thrift::transport;
using namespace ::apache::thrift::server;
using namespace std;

using namespace  ::lin_sniffer;

class LinSnifferServiceHandler : virtual public LinSnifferServiceIf {

 public:

 shared_ptr<Lin_Sniffer> linsniffer_instance;

  LinSnifferServiceHandler() {
    linsniffer_instance = make_shared<Lin_Sniffer>();
  }

};

int main(int argc, char **argv) {
  int port = LIN_SNIFFER_PORT;
  ::apache::thrift::stdcxx::shared_ptr<LinSnifferServiceHandler> handler(new LinSnifferServiceHandler());
  ::apache::thrift::stdcxx::shared_ptr<TProcessor> processor(new LinSnifferServiceProcessor(handler));
  ::apache::thrift::stdcxx::shared_ptr<TServerTransport> serverTransport(new TServerSocket(port));
  ::apache::thrift::stdcxx::shared_ptr<TTransportFactory> transportFactory(new TBufferedTransportFactory());
  ::apache::thrift::stdcxx::shared_ptr<TProtocolFactory> protocolFactory(new TBinaryProtocolFactory());

  TSimpleServer server(processor, serverTransport, transportFactory, protocolFactory);
  server.serve();
  return 0;
}

