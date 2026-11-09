#ifndef CORS_HEADER_H
#define CORS_HEADER_H

#include "oatpp/web/protocol/http/outgoing/Response.hpp"

class CorsHeader {
public:
    static void add(const std::shared_ptr<oatpp::web::protocol::http::outgoing::Response>& response) {
        response->putHeader("Access-Control-Allow-Origin", "*");
        response->putHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        response->putHeader("Access-Control-Allow-Headers", "Content-Type, Authorization");
    }
};

#endif /* CORS_HEADER_H */
