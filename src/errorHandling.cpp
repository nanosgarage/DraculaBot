#include "errorHandling.h"
#include <filesystem>
#include <fstream>
#include <ctime>

namespace ErrorHandling {
    dpp::message logOllamaError(const dpp::http_request_completion_t& response){
        std::filesystem::path errorDir = std::filesystem::temp_directory_path()/"dracula-errors";
        if(!std::filesystem::is_directory(errorDir)){
            std::filesystem::create_directory(errorDir);
        }
        time_t rawTime;
        struct tm* timeInfo;
        char buffer [80];
        time (&rawTime);
        timeInfo = localtime(&rawTime);
        strftime(buffer, sizeof(buffer), "%Y%m%d-%H%M%S.log", timeInfo);
        std::filesystem::path pathToError = errorDir/buffer;
        std::ofstream newErrorFile(pathToError.string());
        newErrorFile << "HTTP STATUS: \n" << response.status << "\nERROR CODE: \n" << response.error << "\nRESPONSE BODY: \n" << response.body << "\n";
        newErrorFile.close();
        std::cout << "Ollama error logged to " << pathToError.string() << " status=" << response.status << std::endl;
        // generic reply to users — no internal details in Discord
        dpp::message msg("*hisses* My coffin lid is stuck. Try again in a moment.");
        return msg;
    }
}
