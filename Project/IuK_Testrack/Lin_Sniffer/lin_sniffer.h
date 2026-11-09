#ifndef LIN_SNIFFER_H
#define LIN_SNIFFER_H

#include <string>
#include <thread>
#include <mutex>
#include <thrift/protocol/TBinaryProtocol.h>
#include <thrift/transport/TSocket.h>
#include <thrift/transport/TTransportUtils.h>

#include "gen-cpp/lin_sniffer_types.h"

#include "../Peripherals/gen-cpp/PeripheralsService.h"
#include "../Peripherals/gen-cpp/peripherals_types.h"

#include "../common/services_ports.h"

#define SERIAL_PORT  "/dev/ttyS0"

using namespace std;
// using namespace apache::thrift;
// using namespace apache::thrift::protocol;
// using namespace apache::thrift::transport;
using namespace peripherals;

namespace lin_sniffer
{
    class Lin_Sniffer
    {

        // Peripherals
        // shared_ptr<TTransport> socket_ph;
        // shared_ptr<TTransport> transport_ph;
        // shared_ptr<TProtocol> protocol_ph;
        // PeripheralsServiceClient client_ph;
        // mutex transport_ph_mutex;

        int serial_port;
        shared_ptr<thread> ref_mainloop;
        shared_ptr<thread> ref_kl30f_loop;
        shared_ptr<thread> ref_kl30b_check;
        bool init_serial();
        void parse_message(uint8_t *data, uint8_t buffer_size);
        void print_buffer(uint8_t* buf, uint8_t n);
        void handle_brc_ctr_kl_30b(uint8_t b);
        void set_clamp_30b(bool state);
        void kl30b_check_loop();

        ClampMode::type clampMode;
        bool clamp30b_state;
        bool was_kl30b_updated;

    public:
        void mainloop();
        void kl30f_thread();
        Lin_Sniffer();
        virtual ~Lin_Sniffer() = default;
    };
}
#endif // LIN_SNIFFER_H
