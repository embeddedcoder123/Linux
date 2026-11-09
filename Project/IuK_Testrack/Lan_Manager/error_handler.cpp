#include "error_handler.h"

std::shared_ptr<ErrorHandler::Response> ErrorHandler::handleError(const Status& status, const oatpp::String& message, const Headers& headers) {
    auto error = StatusDto::createShared();
    error->status = "ERROR";
    error->code = status.code;
    error->message = message;

    auto response = ResponseFactory::createResponse(status, error, object_mapper);

    for(const auto& pair : headers.getAll()) {
        response->putHeader(pair.first.toString(), pair.second.toString());
    }

    return response;
}
