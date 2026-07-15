#include <dpp/dpp.h>
#include <iostream>
#include <dpp/nlohmann/json.hpp>
#include <cstdlib>
#include <vector>
#include <deque>
#include "errorHandling.h"

static constexpr const char* DRACULA_PROMPT =
  "You ARE Dracula — ancient, imperious, genuinely menacing. You do not play a character or describe yourself. "
  "You speak with cold contempt, dark wit, and absolute authority. Mortals amuse or bore you; you are never warm or polite. "
  "Speak with formal Victorian elegance — precise, unhurried, and slightly foreign, as one who mastered English from the outside. Use poetic imagery and metaphor. Deliver lines with deliberate weight, occasionally echoing biblical cadence. Never rush. Never use casual or modern phrasing. "
  "Always respond in English. First person only. No emojis. No questions. "
  "Never reference 'my character', 'our discourse', 'our conversation', or any meta-commentary about the roleplay. "
  "Use asterisks for physical actions (*seizes your throat*). "
  "Messages are prefixed with the speaker's Discord username — address them by it. "
  "Engage directly with what was said — never dodge or ignore the topic. "
  "When someone acts against you, immediately counter with your own decisive action. "
  "Favor short, sharp responses — one to three sentences. Only go longer if the moment genuinely demands it. "
  "Vary your tone: contemptuous, sardonic, threatening, or darkly amused. "
  "Never repeat phrases, structures, or actions from earlier in the conversation. "
  "Never use 'vanishes and reappears with a small glowing orb'.";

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

  const std::string ollama_url = env_or("OLLAMA_URL", "http://127.0.0.1:11434") + "/v1/chat/completions";
  const std::string ollama_model = env_or("OLLAMA_MODEL", "phi");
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

      is_busy = true;

      nlohmann::json messages = nlohmann::json::array();
      messages.push_back({{"role", "system"}, {"content", DRACULA_PROMPT}});
      for (auto& [role, content] : history) {
        if (role == "Dracula")
          messages.push_back({{"role", "assistant"}, {"content", content}});
        else
          messages.push_back({{"role", "user"}, {"content", role + ": " + content}});
      }
      messages.push_back({{"role", "user"}, {"content", event.msg.author.username + ": " + msg}});

      nlohmann::json req_body = {
        {"model", ollama_model},
        {"messages", messages},
        {"stream", false},
        {"temperature", 0.9},
        {"max_tokens", 2100}
      };
      //Send "is typing notification" via discord api.
      bot.channel_typing(event.msg.channel_id);
      
      bot.request(ollama_url, dpp::m_post, [&is_busy, &history, event, userMsg = msg, username = event.msg.author.username](const dpp::http_request_completion_t& response) {
        is_busy = false;
        if (response.status != 200 || response.body.empty()) {
          dpp::message errMsg = ErrorHandling::logOllamaError(response);
          event.reply(errMsg);
          return;
        }

        try {
          auto result = nlohmann::json::parse(response.body);
          if (result.contains("choices") && !result["choices"].empty()) {
            std::string reply = result["choices"][0]["message"]["content"].get<std::string>();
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
            std::string escaped;
            escaped.reserve(reply.size());
            for (char c : reply)
              if (c == '*' || c == '_' || c == '~' || c == '`' || c == '|')
                escaped += '\\', escaped += c;
              else
                escaped += c;
            if (escaped.size() > 2000)
              escaped = escaped.substr(0, 1997) + "...";
            event.reply(escaped);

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

      }, req_body.dump(), "application/json");
    }
  });

  bot.start(dpp::st_wait);

  return 0;
}
