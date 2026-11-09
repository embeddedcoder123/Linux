#ifndef CAN_ERROR_PARSER_H
#define CAN_ERROR_PARSER_H

#include <linux/can/raw.h>
#include <linux/can/error.h>

namespace can_error {

class CanErrorParser {
    private:
        static bool error_type(canid_t id);

        static void check_arbit_lost(__u8 *data);
        static void check_controller_status(__u8 *data);
        static void check_protocol_type(__u8 *data);
        static void check_protocol_location(__u8 *data);
        static void check_transciever_status(__u8 *data);
    public:
        CanErrorParser() = delete;
        ~CanErrorParser() = delete;
        static bool is_error(struct can_frame frame);
        static bool is_error(struct canfd_frame frame);
};

} // namespace

#endif // CAN_ERROR_PARSER_H