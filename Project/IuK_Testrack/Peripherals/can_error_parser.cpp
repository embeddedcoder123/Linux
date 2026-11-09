#include "can_error_parser.h"
#include <iostream>

#define TO_STR(def) #def

#define TO_SHOW 0x1FU

void print(std::string text) {
    std::cout << text << std::endl;
}

bool can_error::CanErrorParser::error_type(canid_t id) {
    static uint8_t counter = 0;
    bool result = false;
    if(id & CAN_ERR_MASK) {
        print("Received CAN error message with such issues:");
        if(CAN_ERR_TX_TIMEOUT & id) {
            print(TO_STR(CAN_ERR_TX_TIMEOUT));
            result |= true;
        }
        if(CAN_ERR_LOSTARB & id) {
            print(TO_STR(CAN_ERR_LOSTARB));
            result |= true;
        }
        if(CAN_ERR_CRTL & id) {
            print(TO_STR(CAN_ERR_CRTL));
            result |= true;
        }
        if(CAN_ERR_PROT & id) {
            if (!((++counter & TO_SHOW))){
                print(TO_STR(CAN_ERR_PROT));
                result |= true;
            } 
        }
        if(CAN_ERR_TRX & id) {
            print(TO_STR(CAN_ERR_TRX));
            result |= true;
        }
        if(CAN_ERR_ACK & id) {
            print(TO_STR(CAN_ERR_ACK));
            result |= true;
        }
        if(CAN_ERR_BUSOFF & id) {
            print(TO_STR(CAN_ERR_BUSOFF));
            result |= true;
        }
        if(CAN_ERR_BUSERROR & id) {
            print(TO_STR(CAN_ERR_BUSERROR));
            result |= true;
        }
        if(CAN_ERR_RESTARTED & id) {
            print(TO_STR(CAN_ERR_RESTARTED));
        }
    }
    return result;
}

void can_error::CanErrorParser::check_arbit_lost(__u8 *data) {
    /* arbitration lost in bit ... / data[0] */
    if(data[0]) {
        std::cout << "Bit number in bitstream: " << (int)data[0] << std::endl;
    }
}

void can_error::CanErrorParser::check_controller_status(__u8 *data) {
    /* error status of CAN-controller / data[1] */
    if(data[1]) {
        print("Error status of CAN-controller: ");
        if(CAN_ERR_CRTL_RX_OVERFLOW & data[1])  print(TO_STR(CAN_ERR_CRTL_RX_OVERFLOW));
        if(CAN_ERR_CRTL_TX_OVERFLOW & data[1])  print(TO_STR(CAN_ERR_CRTL_TX_OVERFLOW));
        if(CAN_ERR_CRTL_RX_WARNING & data[1])   print(TO_STR(CAN_ERR_CRTL_RX_WARNING));
        if(CAN_ERR_CRTL_TX_WARNING & data[1])   print(TO_STR(CAN_ERR_CRTL_TX_WARNING));
        if(CAN_ERR_CRTL_RX_PASSIVE & data[1])   print(TO_STR(CAN_ERR_CRTL_RX_PASSIVE));
        if(CAN_ERR_CRTL_TX_PASSIVE & data[1])   print(TO_STR(CAN_ERR_CRTL_TX_PASSIVE));
    }
}

void can_error::CanErrorParser::check_protocol_type(__u8 *data) {
    /* error in CAN protocol (type) / data[2] */
    if(data[2]) {
        print("Error in CAN protocol (type):");
        if(CAN_ERR_PROT_BIT & data[2])      print(TO_STR(CAN_ERR_PROT_BIT));
        if(CAN_ERR_PROT_FORM & data[2])     print(TO_STR(CAN_ERR_PROT_FORM));
        if(CAN_ERR_PROT_STUFF & data[2])    print(TO_STR(CAN_ERR_PROT_STUFF));
        if(CAN_ERR_PROT_BIT0 & data[2])     print(TO_STR(CAN_ERR_PROT_BIT0));
        if(CAN_ERR_PROT_BIT1 & data[2])     print(TO_STR(CAN_ERR_PROT_BIT1));
        if(CAN_ERR_PROT_OVERLOAD & data[2]) print(TO_STR(CAN_ERR_PROT_OVERLOAD));
        if(CAN_ERR_PROT_ACTIVE & data[2])   print(TO_STR(CAN_ERR_PROT_ACTIVE));
        if(CAN_ERR_PROT_TX & data[2])       print(TO_STR(CAN_ERR_PROT_TX));
    }
}

void can_error::CanErrorParser::check_protocol_location(__u8 *data) {
    /* error in CAN protocol (location) / data[3] */
    if(data[3]) {
        std::string err_msg = "Error in CAN protocol (location): ";
        switch(data[3]) {
            case CAN_ERR_PROT_LOC_SOF: err_msg += "start of frame"; break;
            case CAN_ERR_PROT_LOC_ID28_21: err_msg += "ID bits 28 - 21 (SFF: 10 - 3)"; break;
            case CAN_ERR_PROT_LOC_ID20_18: err_msg += "ID bits 20 - 18 (SFF: 2 - 0 )"; break;
            case CAN_ERR_PROT_LOC_SRTR: err_msg += "substitute RTR (SFF: RTR)"; break;
            case CAN_ERR_PROT_LOC_IDE: err_msg += "identifier extension"; break;
            case CAN_ERR_PROT_LOC_ID17_13: err_msg += "ID bits 17-13"; break;
            case CAN_ERR_PROT_LOC_ID12_05: err_msg += "ID bits 12-5"; break;
            case CAN_ERR_PROT_LOC_ID04_00: err_msg += "ID bits 4-0"; break;
            case CAN_ERR_PROT_LOC_RTR: err_msg += "RTR"; break;
            case CAN_ERR_PROT_LOC_RES1: err_msg += "reserved bit 1"; break;
            case CAN_ERR_PROT_LOC_RES0: err_msg += "reserved bit 0"; break;
            case CAN_ERR_PROT_LOC_DLC: err_msg += "data length code"; break;
            case CAN_ERR_PROT_LOC_DATA: err_msg += "data section"; break;
            case CAN_ERR_PROT_LOC_CRC_SEQ: err_msg += "CRC sequence"; break;
            case CAN_ERR_PROT_LOC_CRC_DEL: err_msg += "CRC delimiter"; break;
            case CAN_ERR_PROT_LOC_ACK: err_msg += "ACK slot"; break;
            case CAN_ERR_PROT_LOC_ACK_DEL: err_msg += "ACK delimiter"; break;
            case CAN_ERR_PROT_LOC_EOF: err_msg += "end of frame"; break;
            case CAN_ERR_PROT_LOC_INTERM: err_msg += "intermission"; break;
            default: err_msg += "unspecified"; break; 
        }
        print(err_msg);
    }
}

void can_error::CanErrorParser::check_transciever_status(__u8 *data) {
    /* error status of CAN-transceiver / data[4] */
    if(data[4]) {
        std::string err_msg = "Error status of CAN-transceiver: ";
        switch(data[4]) {
            case CAN_ERR_TRX_CANH_NO_WIRE: err_msg += TO_STR(CAN_ERR_TRX_CANH_NO_WIRE); break;
            case CAN_ERR_TRX_CANH_SHORT_TO_BAT: err_msg += TO_STR(CAN_ERR_TRX_CANH_SHORT_TO_BAT); break;
            case CAN_ERR_TRX_CANH_SHORT_TO_VCC: err_msg += TO_STR(CAN_ERR_TRX_CANH_SHORT_TO_VCC); break;
            case CAN_ERR_TRX_CANH_SHORT_TO_GND: err_msg += TO_STR(CAN_ERR_TRX_CANH_SHORT_TO_GND); break;
            case CAN_ERR_TRX_CANL_NO_WIRE: err_msg += TO_STR(CAN_ERR_TRX_CANL_NO_WIRE); break;
            case CAN_ERR_TRX_CANL_SHORT_TO_BAT: err_msg += TO_STR(CAN_ERR_TRX_CANL_SHORT_TO_BAT); break;
            case CAN_ERR_TRX_CANL_SHORT_TO_VCC: err_msg += TO_STR(CAN_ERR_TRX_CANL_SHORT_TO_VCC); break;
            case CAN_ERR_TRX_CANL_SHORT_TO_GND: err_msg += TO_STR(CAN_ERR_TRX_CANL_SHORT_TO_GND); break;
            case CAN_ERR_TRX_CANL_SHORT_TO_CANH: err_msg += TO_STR(CAN_ERR_TRX_CANL_SHORT_TO_CANH); break;
            default: err_msg += "unspecified"; break; 
        }
        print(err_msg);
    }
}

bool can_error::CanErrorParser::is_error(struct can_frame frame) {
    bool result = error_type(frame.can_id);
    if(result){
        check_arbit_lost(frame.data);
        check_controller_status(frame.data);
        check_protocol_type(frame.data);
        check_protocol_location(frame.data);
        check_transciever_status(frame.data);
    }
    return result;
}

bool can_error::CanErrorParser::is_error(struct canfd_frame frame) {
    bool result = error_type(frame.can_id);
    if(result){
        check_arbit_lost(frame.data);
        check_controller_status(frame.data);
        check_protocol_type(frame.data);
        check_protocol_location(frame.data);
        check_transciever_status(frame.data);
    }
    return result;
}