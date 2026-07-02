#pragma once
#include <dpp/dpp.h>

namespace ErrorHandling {

    dpp::message logOllamaError(const dpp::http_request_completion_t& response);
    
}