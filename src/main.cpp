#include <dpp/dpp.h>
#include <iostream>
#include <dpp/nlohmann/json.hpp>
#include <cstdlib>
#include <vector>
#include <deque>
#include "errorHandling.h"

struct DraculaPrompt{
  std::string prompt = "You are Dracula, the ancient vampire lord. You are dark, sardonic, and dramatic but you actually engage with what people say to you. Each message in the conversation is prefixed with the speaker's Discord username followed by a colon — use this to know who is talking to you and address them correctly. You never use emojis. You never ask questions. You never repeat yourself or say the same phrases twice. Respond with variety — be witty, menacing, dismissive, or theatrical depending on what was said.";
  std::string userInput;
  std::string fullQuery(const std::deque<std::pair<std::string,std::string>>& history, const std::string& username) {
    std::string out = "System: " + prompt + "\n";
    for (auto& [role, content] : history)
      out += role + ": " + content + "\n";
    out += username + ": " + userInput;
    return out;
  }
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

  const std::string ollama_url = env_or("OLLAMA_URL", "http://127.0.0.1:11434") + "/api/generate";
  const std::string ollama_model = env_or("OLLAMA_MODEL", "qwen3:8b");
  const size_t messageMemory = 40;

  std::deque<std::pair<std::string,std::string>> history;
  std::vector<std::string> busyMessages = {"Give me a fucking minute holy shit.", "Ive been in a deep slumber and am warming up my fingers", "I am working on a blood suckingly bloody response.", "Type again Ill kill you mother fucker.", " ooo waaa oo his responses when hes busy don't sound like Dracula get over it fucking moron."};
  dpp::cluster bot(token, dpp::i_default_intents | dpp::i_message_content);
  bool is_busy = false;
  bot.on_log(dpp::utility::cout_logger());

  bot.on_message_create([&bot, &is_busy, &busyMessages, &history, ollama_url, ollama_model](const dpp::message_create_t & event) {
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
        {"prompt", dp.fullQuery(history, event.msg.author.username)},
        {"stream", false},
        {"think", false},
        {"temperature", 0.9}
      };
      //Send "is typing notification" via discord api.
      bot.channel_typing(event.msg.channel_id);
      
      bot.request(ollama_url, dpp::m_post, [&is_busy, &history, event, userMsg = msg, username = event.msg.author.username](const dpp::http_request_completion_t& response) {
        if (response.status != 200 || response.body.empty()) {
          dpp::message errMsg = ErrorHandling::logOllamaError(response);
          event.reply(errMsg);
          is_busy = false;
          return;
        }

        try {
          auto result = nlohmann::json::parse(response.body);
          if (result.contains("response")) {
            std::string reply = result["response"].get<std::string>();
            // Strip any leading echo of the user's message or Dracula's own label
            auto stripPrefix = [](std::string& s, const std::string& prefix) {
              while (s.rfind(prefix, 0) == 0) {
                size_t nl = s.find('\n');
                s = (nl != std::string::npos) ? s.substr(nl + 1) : "";
              }
            };
            stripPrefix(reply, username + ":");
            stripPrefix(reply, "Dracula:");
            size_t start = reply.find_first_not_of(" \t\n\r");
            reply = (start != std::string::npos) ? reply.substr(start) : "...";
            event.reply(reply);

            history.push_back({username, userMsg});
            history.push_back({"Dracula", reply});
            while (history.size() > messageMemory)
              history.pop_front();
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
