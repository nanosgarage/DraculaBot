#include "errorHandling.h"

namespace ErrorHandling {
    dpp::message logOllamaError(const dpp::http_request_completion_t& response){
        std::filesystem::path activeDir = std::filesystem::current_path();
        std::filesystem::path errorDir = activeDir/"Errors";
        if(!std::filesystem::is_directory(errorDir)){
            std::filesystem::create_directory(errorDir);
        }
        /*
        https://cplusplus.com/reference/ctime/strftime/
        idk if good way for time.
        */
        time_t rawTime;
        struct tm* timeInfo;
        char buffer [17];
        time (&rawTime);
        timeInfo = localtime(&rawTime);
        strftime(buffer, 80, "%I_%M_%S%p.log", timeInfo);
        std::filesystem::path pathToError = errorDir/buffer;
        std::ofstream newErrorFile;
        newErrorFile.open(pathToError.string());
        newErrorFile << "HTTP STATUS: \n" << response.status << "\nERROR CODE: \n" << response.error << "\nRESPONSE BODY: \n" << response.body << "\n";
        newErrorFile.close();

        dpp::message msg("Error: Ollama sent an empty response or the server is down. See attached error for more info ");
        msg.add_file(buffer, dpp::utility::read_file(pathToError.string()));
        return msg;
    }
}