#include <dpp/dpp.h>
#include <iostream>
#include <dpp/nlohmann/json.hpp>
#include <cstdlib>
#include <vector>
#include "errorHandling.h"

struct DraculaPrompt{
  std::string prompt = "You are Dracula, you never use emojis and under no circumstances do you ever ask a question";
  std::string userInput;
  std::string fullQuery() {return "System: " + prompt + "\n User: " + userInput;}
    };

// Read an environment variable, falling back to a default if it is unset/empty.
static std::string env_or(const char* name, const std::string& fallback) {
  const char* value = std::getenv(name);
  return (value && *value) ? std::string(value) : fallback;
}

int main() {
  srand(time(0));

  const char* token = std::getenv("DISCORD_TOKEN");
  if (!token || !*token) {
    std::cerr << "DISCORD_TOKEN is not set. Export it or provide it via a .env file." << std::endl;
    return 1;
  }

  // Base URL of the Ollama server (e.g. http://ollama:11434 inside docker compose).
  const std::string ollama_url = env_or("OLLAMA_URL", "http://127.0.0.1:11434") + "/api/generate";
  const std::string ollama_model = env_or("OLLAMA_MODEL", "qwen3:8b");

  std::vector<std::string> busyMessages = {"Give me a fucking minute holy shit.", "Ive been in a deep slumber and am warming up my fingers", "I am working on a blood suckingly bloody response.", "Type again Ill kill you mother fucker.", " ooo waaa oo his responses when hes busy don't sound like Dracula get over it fucking moron."};
    dpp::cluster bot(token, dpp::i_default_intents | dpp::i_message_content);
    bool is_busy = false;
    bot.on_log(dpp::utility::cout_logger());

    bot.on_message_create([&bot, &is_busy, &busyMessages, ollama_url, ollama_model](const dpp::message_create_t & event) {
      if(event.msg.author.is_bot()) return;
      std::string msg = event.msg.content;
      std::cout << "User message: " << msg << "|| Is busy: " << is_busy <<std::endl; 
      if (msg.find("Dracula") != std::string::npos || msg.find("dracula") != std::string::npos){
	
	if (is_busy) {
	  int randIndex = rand() % busyMessages.size();
	  event.reply(busyMessages[randIndex]);
	  return;
	}
	
        DraculaPrompt dp;
        dp.userInput = msg;
	is_busy = true;
        nlohmann::json req_body = {
	  {"model", ollama_model},
	  {"prompt", dp.fullQuery()},
	  {"stream", false},
	  {"think", false}
	};

    bot.request(ollama_url, dpp::m_post, [&is_busy, event](const dpp::http_request_completion_t& response) {
	  if (response.status != 200 || response.body.empty()) {
      dpp::message msg = ErrorHandling::logOllamaError(response);
      event.reply(msg);
      is_busy = false;
		  return;
	  }
	  
	  try {
	    auto result = nlohmann::json::parse(response.body);
	    if (result.contains("response")) {
	      event.reply(result["response"].get<std::string>());
	    }
	  }
	  catch (const nlohmann::json::parse_error& e) {
	    std::cout << "JSON Parse Error: " << e.what() << std::endl;
	    event.reply("Error: Failed to understand response from ollama.");
	  }
	  is_busy = false;
	  
        }, req_body.dump(), "application/json");
      }
    });

    bot.start(dpp::st_wait);

    return 0;
}
