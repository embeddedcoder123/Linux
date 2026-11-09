#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#include "dto/status_dto.h"

#include "oatpp/web/server/handler/ErrorHandler.hpp"
#include "oatpp/web/protocol/http/outgoing/ResponseFactory.hpp"

class ErrorHandler : public oatpp::web::server::handler::ErrorHandler {
private:
    typedef oatpp::web::protocol::http::outgoing::Response Response;
    typedef oatpp::web::protocol::http::Status Status;
    typedef oatpp::web::protocol::http::outgoing::ResponseFactory ResponseFactory;

    std::shared_ptr<oatpp::data::mapping::ObjectMapper> object_mapper;
public:
    ErrorHandler(const std::shared_ptr<oatpp::data::mapping::ObjectMapper>& object_mapper) : object_mapper(object_mapper) {}
    std::shared_ptr<Response> handleError(const Status& status, const oatpp::String& message, const Headers& headers) override;
};

#endif /* ERROR_HANDLER_H */
