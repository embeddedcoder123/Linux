#ifndef BOOK_BENCH_CONTROLLER_H
#define BOOK_BENCH_CONTROLLER_H

#include "../service/system_monitor_service.h"
#include "../cors_header.h"

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"
#include "../dto/bench_book_dto.h"
#include "../../common/file_driver.h"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include OATPP_CODEGEN_BEGIN(ApiController)

class benchBooking {
    private:
        oatpp::Object<BenchBookingDto> currentBooking;
        std::string Benchbook_file_path = "/IuK/sp25/bench_book.json";
        FileDriver Benchbook_file = FileDriver(Benchbook_file_path, get_default_BenchData());
    public:
        benchBooking() {
            currentBooking = BenchBookingDto::createShared();
            currentBooking = jsonToDto(Benchbook_file.get());
            if(currentBooking) {
                std::cout << "status: " << (currentBooking->status ? "true" : "false") << "\n";
                
                std::cout << "information: " << (currentBooking->message ? currentBooking->message->c_str() : "null") << "\n";
            }    
        }

        oatpp::Object<BenchBookingDto> jsonToDto(const nlohmann::json& jsonObj) {

            std::string jsonStdStr = jsonObj.dump();
            oatpp::String jsonStr = jsonStdStr.c_str();
        
            auto objectMapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
        
            try {
                auto dto = objectMapper->readFromString<oatpp::Object<BenchBookingDto>>(jsonStr);
                return dto;
            } catch (const std::exception &e) {
                OATPP_LOGE("JSON_TO_DTO", "Failed to parse JSON into DTO: %s", e.what());
                return nullptr;  // Return null if parsing fails
            }
        }

        oatpp::Object<BenchBookingDto> get_bench_booking() {
            return currentBooking;
        }
    
        void set_bench_booking(const oatpp::Object<BenchBookingDto>& dto) {
            // Oatpp JSON mapper
             auto objectMapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
             objectMapper->getSerializer()->getConfig()->useBeautifier = true;

            oatpp::String jsonStr = objectMapper->writeToString(dto);

            nlohmann::json jsonObj = nlohmann::json::parse(jsonStr->c_str());
            Benchbook_file.save(jsonObj);

            currentBooking = dto;
        }

        bool delete_bench_booking() {
            currentBooking->status = false; currentBooking->message = "";
            auto objectMapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
            objectMapper->getSerializer()->getConfig()->useBeautifier = true;

            oatpp::String jsonStr = objectMapper->writeToString(currentBooking);

            nlohmann::json jsonObj = nlohmann::json::parse(jsonStr->c_str());
            Benchbook_file.save(jsonObj);
            nlohmann::json returnVlaue = Benchbook_file.get();
            std::cout << "bench booked status is : " << returnVlaue["status"] << std::endl;
            return (!returnVlaue["status"]);
        }

        nlohmann::json get_default_BenchData(){
            json result;
            result["status"] = false;
            result["message"] = "If you have any question, please contact testbench owner.";

            return result;
        } 
    };

class BookBenchController : public oatpp::web::server::api::ApiController {
public:
    BookBenchController(OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
        : oatpp::web::server::api::ApiController(objectMapper) {}

private:
    benchBooking benchBookingInst;

public:
    static std::shared_ptr<BookBenchController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper))
    {
        return std::make_shared<BookBenchController>(objectMapper);
    }

    ENDPOINT_INFO(getBenchBooking) {
        info->summary = "Get bench booking details";
        info->addResponse<Object<BenchBookingDto>>(Status::CODE_200, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }

    ENDPOINT("GET", "/api/benchBooking", getBenchBooking) {
        auto dto = benchBookingInst.get_bench_booking();

        auto response = createDtoResponse(Status::CODE_200, dto);
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(setBenchBooking) {
        info->summary = "Set bench booking details";
        info->addConsumes<Object<BenchBookingDto>>("application/json");
        info->addResponse<String>(Status::CODE_204, "application/json");
    }

    ENDPOINT("PUT", "/api/benchBooking", setBenchBooking,
             BODY_DTO(Object<BenchBookingDto>, dto)) {
                
        dto->status = true;
        benchBookingInst.set_bench_booking(dto);

        auto response = createResponse(Status::CODE_204, "");
        response->putHeader(Header::CONTENT_TYPE, "application/json");
        CorsHeader::add(response);
        return response;
    }

    ENDPOINT_INFO(deleteBenchBooking) {
        info->summary = "Unlock testbench";
        info->addResponse<oatpp::String>(Status::CODE_204, "application/json");
        info->addResponse<Object<StatusDto>>(Status::CODE_500, "application/json");
    }
    
    ENDPOINT("DELETE", "/api/benchBooking", deleteBenchBooking) {
    
        std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> response;
    
        if (benchBookingInst.delete_bench_booking()) {
            // 204 No Content must not include a body
            response = createResponse(Status::CODE_204,"");
        } else {
            auto status = StatusDto::createShared();
            status->status = "ERROR";
            status->code = 500;
            status->message = "Internal Server error";
    
            response = createDtoResponse(Status::CODE_500, status);
        }
    
        CorsHeader::add(response);
        return response;
    }
};
#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* BOOK_BENCH_CONTROLLER_H */