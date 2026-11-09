#ifndef CAN_MESSAGE_DTO_H
#define CAN_MESSAGE_DTO_H

#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)

class CanMessageDto : public oatpp::DTO {

    DTO_INIT(CanMessageDto, DTO)

    DTO_FIELD_INFO(index_no) {
        info->description = "Unique identifier of the message";
    }
    DTO_FIELD(UInt16, index_no);

    DTO_FIELD_INFO(msg_id) {
        info->description = "Message ID (Hexadecimal number with max. of 4 digits, doesn't have to be unique)";
    }
    DTO_FIELD(String, msg_id);

    DTO_FIELD_INFO(data) {
        info->description = "Payload (Hexadecimal number)";
    }
    DTO_FIELD(String, data);

    DTO_FIELD_INFO(cyclic) {
        info->description = "Whether this message is cyclic.";
    }
    DTO_FIELD(Boolean, cyclic);

    DTO_FIELD_INFO(cycletime) {
        info->description = "cycletime in ms (50, 100 or 200)";
    }
    DTO_FIELD(UInt8, cycletime);

    DTO_FIELD_INFO(isRunning) {
        info->description = "Whether this message is transmitted.";
    }
    DTO_FIELD(Boolean, isRunning);

    DTO_FIELD_INFO(name) {
        info->description = "Name of the message.";
    }
    DTO_FIELD(String, name);
};

#include OATPP_CODEGEN_END(DTO)

#endif /* CAN_MESSAGE_DTO_H */
