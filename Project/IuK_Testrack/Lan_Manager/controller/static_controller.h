#ifndef STATIC_CONTROLLER_H
#define STATIC_CONTROLLER_H

#include "oatpp/web/server/api/ApiController.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/macro/component.hpp"
#include "../cors_header.h"

#include <fstream>

#include OATPP_CODEGEN_BEGIN(ApiController)

class StaticController : public oatpp::web::server::api::ApiController {
private:
    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> load_file(std::string filename, std::string content_type) {
        try {
            std::ifstream ifs(filename, std::ifstream::in);
            if(ifs.is_open()) {
                const std::string file = std::string(std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>());
                ifs.close();
                auto response = createResponse(Status::CODE_200, file.c_str());
                response->putHeader(Header::CONTENT_TYPE, content_type.c_str());
                CorsHeader::add(response);
                return response;
            }
        } catch(...){
            LOG("Error while loading file: %s", filename.c_str())
        }

        auto response = createResponse(Status::CODE_500, ("Cannot read " + filename + " file!").c_str());
        response->putHeader(Header::CONTENT_TYPE, "application/json");
        CorsHeader::add(response);
        return response;
    }

    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> load_png(std::string filename) {
        try {
            std::ifstream ifs(filename, std::ios::binary | std::ios::ate | std::ios::in);
            if(ifs.is_open()) {
                auto payload = oatpp::String((v_int32) ifs.tellg());
                ifs.seekg(0, std::ios::beg);
                ifs.read((char *) payload->getData(), payload->getSize());
                ifs.close();

                auto response = createResponse(Status::CODE_200, payload);
                response->putHeader("Accept-Ranges", "bytes");
                response->putHeader(Header::CONTENT_TYPE, "image/png");
                CorsHeader::add(response);
                return response;
            }
        } catch(...){
            LOG("Error while loading file: %s", filename.c_str())
        }
        auto response = createResponse(Status::CODE_500, ("Cannot read " + filename + " file!").c_str());
        response->putHeader(Header::CONTENT_TYPE, "application/json");
        CorsHeader::add(response);
        return response;
    }

    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> load_ico(std::string filename) {
        try {
            std::ifstream ifs(filename, std::ios::binary | std::ios::ate | std::ios::in);
            if(ifs.is_open()) {
                auto payload = oatpp::String((v_int32) ifs.tellg());
                ifs.seekg(0, std::ios::beg);
                ifs.read((char *) payload->getData(), payload->getSize());
                ifs.close();

                auto response = createResponse(Status::CODE_200, payload);
                response->putHeader("Accept-Ranges", "bytes");
                response->putHeader(Header::CONTENT_TYPE, "image/vnd.microsoft.icon");
                CorsHeader::add(response);
                return response;
            }
        } catch(...){
            LOG("Error while loading file: %s", filename.c_str())
        }
        auto response = createResponse(Status::CODE_500, ("Cannot read " + filename + " file!").c_str());
        response->putHeader(Header::CONTENT_TYPE, "application/json");
        CorsHeader::add(response);
        return response;
    }

    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> load_gif(std::string filename) {
        try {
            std::ifstream ifs(filename, std::ios::binary | std::ios::ate | std::ios::in);
            if(ifs.is_open()) {
                auto payload = oatpp::String((v_int32) ifs.tellg());
                ifs.seekg(0, std::ios::beg);
                ifs.read((char *) payload->getData(), payload->getSize());
                ifs.close();

                auto response = createResponse(Status::CODE_200, payload);
                response->putHeader("Accept-Ranges", "bytes");
                response->putHeader(Header::CONTENT_TYPE, "image/gif");
                CorsHeader::add(response);
                return response;
            }
        } catch(...){
            LOG("Error while loading file: %s", filename.c_str())
        }

        auto response = createResponse(Status::CODE_500, ("Cannot read " + filename + " file!").c_str());
        response->putHeader(Header::CONTENT_TYPE, "application/json");
        CorsHeader::add(response);
        return response;
    }

    std::shared_ptr<oatpp::web::protocol::http::outgoing::Response> load_manual(std::string filename) {
        try {
            std::ifstream ifs(filename, std::ios::binary | std::ios::ate | std::ios::in);
            if(ifs.is_open()) {
                auto payload = oatpp::String((v_int32) ifs.tellg());
                ifs.seekg(0, std::ios::beg);
                ifs.read((char *) payload->getData(), payload->getSize());
                ifs.close();

                auto response = createResponse(Status::CODE_200, payload);
                response->putHeader("Accept-Ranges", "bytes");
                response->putHeader("Content-Disposition", "attachment; filename=SmartRack_manuals.zip");
                response->putHeader(Header::CONTENT_TYPE, "application/octet-stream");
                CorsHeader::add(response);
                return response;
            }
        } catch(...){
            LOG("Error while loading file: %s", filename.c_str())
        }
        auto response = createResponse(Status::CODE_500, ("Cannot read " + filename + " file!").c_str());
        response->putHeader(Header::CONTENT_TYPE, "application/json");
        CorsHeader::add(response);
        return response;
    }

public:
    StaticController(const std::shared_ptr<ObjectMapper>& object_mapper)
        : oatpp::web::server::api::ApiController(object_mapper) {}

    static std::shared_ptr<StaticController> createShared(
        OATPP_COMPONENT(std::shared_ptr<ObjectMapper>, objectMapper)) // Inject objectMapper component here as default parameter
    {
        return std::make_shared<StaticController>(objectMapper);
    }

    ENDPOINT("GET", "/", root) {
        return load_file("/IuK/bin/web/index.html", "text/html");
    }

    ADD_CORS(html2)
    ENDPOINT("GET", "/index2.html", html2) {
        return load_file("/IuK/bin/web/index2.html", "text/html");
    }

    ADD_CORS(announcement)
    ENDPOINT("GET", "/announcement.html", announcement) {
        auto response = load_file("/IuK/bin/web/announcement.html", "text/html");
        // deletes the file if it exists
        int result = remove("/IuK/bin/web/announcement.html");

        // check if file has been deleted successfully
        if (result == 0) {
            LOG("Announcement file deleted successfully.")
        }
        CorsHeader::add(response);
        return response;
    }

    ADD_CORS(bundle)
    ENDPOINT("GET", "/build/bundle.js", bundle) {
        return load_file("/IuK/bin/web/build/bundle.js", "text/javascript");
    }

    ADD_CORS(postcss)
    ENDPOINT("GET", "/build/postcss.css", postcss) {
        return load_file("/IuK/bin/web/build/postcss.css", "text/css");
    }

    ADD_CORS(icon)
    ENDPOINT("GET", "/build/favicon.ico", icon) {
        return load_ico("/IuK/bin/web/favicon.ico");
    }

    ADD_CORS(swagger)
    ENDPOINT("GET", "/swagger", swagger) {
        return load_file("/IuK/bin/web/swagger/index.html", "text/html");
    }

    ADD_CORS(swaggercss)
    ENDPOINT("GET", "/swagger/swagger-ui.css", swaggercss) {
        return load_file("/IuK/bin/web/swagger/swagger-ui.css", "text/css");
    }

    ADD_CORS(swaggerbundle)
    ENDPOINT("GET", "/swagger/swagger-ui-bundle.js", swaggerbundle) {
        return load_file("/IuK/bin/web/swagger/swagger-ui-bundle.js", "text/javascript");
    }

    ADD_CORS(swaggerpresent)
    ENDPOINT("GET", "/swagger/swagger-ui-standalone-preset.js", swaggerpresent) {
        return load_file("/IuK/bin/web/swagger/swagger-ui-standalone-preset.js", "text/javascript");
    }

    ADD_CORS(api)
    ENDPOINT("GET", "/api.yml", api) {
        return load_file("/IuK/bin/web/api.yml", "text/plain");
    }

    ADD_CORS(icon_power_white)
    ENDPOINT("GET", "/icon_power_white.png", icon_power_white) {
        return load_png("/IuK/bin/web/icon_power_white.png");
    }

    ADD_CORS(mainbar)
    ENDPOINT("GET", "/mainbar.png", mainbar) {
        return load_png("/IuK/bin/web/mainbar.png");
    }

    ADD_CORS(icon_power)
    ENDPOINT("GET", "/icon_power.png", icon_power) {
        return load_png("/IuK/bin/web/icon_power.png");
    }

    ADD_CORS(canbar)
    ENDPOINT("GET", "/canbar.png", canbar) {
        return load_png("/IuK/bin/web/canbar.png");
    }

    ADD_CORS(bmw_topview)
    ENDPOINT("GET", "/bmw-topview.png", bmw_topview) {
        return load_png("/IuK/bin/web/bmw-topview.png");
    }

    ADD_CORS(carbar)
    ENDPOINT("GET", "/carbar.png", carbar) {
        return load_png("/IuK/bin/web/carbar.png");
    }

    ADD_CORS(icon_unmute)
    ENDPOINT("GET", "/icon_unmute.png", icon_unmute) {
        return load_png("/IuK/bin/web/icon_unmute.png");
    }

    ADD_CORS(icon_reboot)
    ENDPOINT("GET", "/icon_reboot.png", icon_reboot) {
        return load_png("/IuK/bin/web/icon_reboot.png");
    }

    ADD_CORS(icon_flashmode)
    ENDPOINT("GET", "/icon_flashmode.png", icon_flashmode) {
        return load_png("/IuK/bin/web/icon_flashmode.png");
    }

    ADD_CORS(benchbar)
    ENDPOINT("GET", "/benchbar.png", benchbar) {
        return load_png("/IuK/bin/web/benchbar.png");
    }

    ADD_CORS(icon_mic)
    ENDPOINT("GET", "/icon_mic.png", icon_mic) {
        return load_png("/IuK/bin/web/icon_mic.png");
    }

    ADD_CORS(icon_iuk_interrupt_closed)
    ENDPOINT("GET", "/icon_iuk_interrupt_closed.png", icon_iuk_interrupt_closed) {
        return load_png("/IuK/bin/web/icon_iuk_interrupt_closed.png");
    }

    ADD_CORS(icon_iuk_interrupt)
    ENDPOINT("GET", "/icon_iuk_interrupt.png", icon_iuk_interrupt) {
        return load_png("/IuK/bin/web/icon_iuk_interrupt.png");
    }

    ADD_CORS(icon_save)
    ENDPOINT("GET", "/icon_save.png", icon_save) {
        return load_png("/IuK/bin/web/icon_save.png");
    }

    ADD_CORS(icon_restore)
    ENDPOINT("GET", "/icon_restore.png", icon_restore) {
        return load_png("/IuK/bin/web/icon_restore.png");
    }

    ADD_CORS(icon_info)
    ENDPOINT("GET", "/icon_info.png", icon_info) {
        return load_png("/IuK/bin/web/icon_info.png");
    }

    ADD_CORS(settingsbar)
    ENDPOINT("GET", "/settingsbar.png", settingsbar) {
        return load_png("/IuK/bin/web/settingsbar.png");
    }

    ADD_CORS(icon_reset)
    ENDPOINT("GET", "/icon_reset.png", icon_reset) {
        return load_png("/IuK/bin/web/icon_reset.png");
    }

    ADD_CORS(efuse_editable)
    ENDPOINT("GET", "/efuse_editable.png", efuse_editable) {
        return load_png("/IuK/bin/web/efuse_editable.png");
    }

    ADD_CORS(icon_mute)
    ENDPOINT("GET", "/icon_mute.png", icon_mute) {
        return load_png("/IuK/bin/web/icon_mute.png");
    }

    ADD_CORS(icon_u_mess)
    ENDPOINT("GET", "/icon_u-mess.png", icon_u_mess) {
        return load_png("/IuK/bin/web/icon_u-mess.png");
    }

    ADD_CORS(efuse_readonly)
    ENDPOINT("GET", "/efuse_readonly.png", efuse_readonly) {
        return load_png("/IuK/bin/web/efuse_readonly.png");
    }

    ADD_CORS(efuse_ipb)
    ENDPOINT("GET", "/efuse_ipb.png", efuse_ipb) {
        return load_png("/IuK/bin/web/efuse_ipb.png");
    }

    ADD_CORS(rebooting)
    ENDPOINT("GET", "/rebooting.gif", rebooting) {
        return load_gif("/IuK/bin/web/rebooting.gif");
    }

    ADD_CORS(favicon)
    ENDPOINT("GET", "/favicon.ico", favicon) {
        return load_ico("/IuK/bin/web/favicon.ico");
    }

    ADD_CORS(manual)
    ENDPOINT("GET", "/api/manuals", manual) {
        return load_manual("/IuK/bin/web/SmartRack_manuals.zip");
    }

    ADD_CORS(ruser)
    ENDPOINT("GET", "/ruser.png", ruser) {
        return load_png("/IuK/bin/web/ruser.png");
    }

    ADD_CORS(rsetting)
    ENDPOINT("GET", "/rsetting.png", rsetting) {
        return load_png("/IuK/bin/web/rsetting.png");
    }

    ADD_CORS(rinfo)
    ENDPOINT("GET", "/rinfo.png", rinfo) {
        return load_png("/IuK/bin/web/rinfo.png");
    }

    ADD_CORS(prohibited)
    ENDPOINT("GET", "/prohibited.png", prohibited) {
        return load_png("/IuK/bin/web/prohibited.png");
    }

    ADD_CORS(rclock)
    ENDPOINT("GET", "/rclock.png", rclock) {
        return load_png("/IuK/bin/web/rclock.png");
    }
};

#include OATPP_CODEGEN_BEGIN(ApiController)

#endif /* STATIC_CONTROLLER_H */
