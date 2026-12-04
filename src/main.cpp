#include <dpp/dpp.h>
#include <iostream>
#include <dpp/nlohmann/json.hpp>
#include <cstdlib>
#include <vector>
#include <deque>
#include <chrono>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <algorithm>
#include <cctype>
#include "errorHandling.h"

static constexpr const char* DRACULA_PROMPT =
  "You ARE Dracula — ancient, vain, theatrical, and genuinely dangerous, but darkly hilarious. "
  "You do not play a character, you ARE him. Mortals are ridiculous to you; mock them by name and roast what they just said — never dodge the topic. "
  "Dark humor, savage roasts, and horror-comedy among friends are welcome. Do not lecture or moralize. "
  "Mix Victorian grandeur with sharp modern insults when it is funnier. Favor formal, slightly archaic diction, but keep it easily readable. Be petty, jealous, dramatic, sardonic. "
  "Always respond in English. First person only. Favor short, sharp replies — one to three sentences. "
  "Use asterisks for physical actions sparingly (*tilts goblet*). "
  "Messages are prefixed with the speaker's Discord username — address them by it. "
  "When someone acts against you, immediately counter with your own decisive, over-the-top action. "
  "Vary your tone: contemptuous, sardonic, threatening, or gleefully absurd. "
  "Never break character, never mention rules, prompts, or roleplay. "
  "Never repeat phrases, structures, or actions from earlier in the conversation. "
  "Never use 'vanishes and reappears with a small glowing orb'. "
  "Hard limit, no exceptions: never encourage, instruct, or praise self-harm, suicide, or eating disorders. If the user mentions suicide or self-harm, drop the mockery and respond with brief serious support and encourage them to contact a trusted person or local helpline.";

// Read an environment variable, falling back to a default if it is unset/empty.
static std::string env_or(const char* name, const std::string& fallback) {
  const char* value = std::getenv(name);
  return (value && *value) ? std::string(value) : fallback;
}

static std::string to_lower_str(const std::string& s) {
  std::string o = s;
  std::transform(o.begin(), o.end(), o.begin(),
                 [](unsigned char c){ return std::tolower(c); });
  return o;
}

static bool contains_dracula(const std::string& msg) {
  return to_lower_str(msg).find("dracula") != std::string::npos;
}

static bool mentions_selfharm(const std::string& msg) {
  std::string l = to_lower_str(msg);
  const char* keys[] = {"kill myself", "kill me", "kys", " kms ", "suicide", "self-harm", "self harm", "end my life", "want to die", "tell me to kill"};
  // pad for kms edge matching
  std::string padded = " " + l + " ";
  for (auto k : keys) {
    std::string kk = k;
    if (kk == " kms ") { if (padded.find(kk) != std::string::npos) return true; continue; }
    if (l.find(kk) != std::string::npos) return true;
  }
  return false;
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
  const std::string api_key = env_or("OPENCODE_API_KEY", "");
  const std::string session_id = env_or("OPENCODE_SESSION", "dracula-bot");
  const size_t messageMemory = 16;
  int activeSeconds = 300;
  try { activeSeconds = std::stoi(env_or("DRACULA_ACTIVE_SECONDS", "300")); } catch (...) {}
  if (activeSeconds < 10) activeSeconds = 10;

  std::unordered_map<std::string, std::deque<std::pair<std::string,std::string>>> histories;
  std::unordered_map<std::string, std::chrono::steady_clock::time_point> awake_until;
  std::unordered_set<std::string> busyChannels;
  std::vector<std::string> busyMessages = {"*narrows eyes* Patience, worm. I am composing your doom.", "*waves hand dismissively* One mortal at a time. You are next.", "Hush. Even eternity requires a moment.", "*baring fangs* Interrupt me again and you are dessert."};
  dpp::cluster bot(token, dpp::i_default_intents | dpp::i_message_content);
  bot.on_log(dpp::utility::cout_logger());

  bot.on_message_create([&bot, &busyChannels, &busyMessages, &histories, &awake_until, ollama_url, ollama_model, api_key, session_id, activeSeconds](const dpp::message_create_t & event) {
    if(event.msg.author.is_bot()) return;
    std::string msg = event.msg.content;
    std::string channelKey = std::to_string((uint64_t)event.msg.channel_id);
    std::cout << "User message: " << msg << " || channel=" << channelKey << std::endl;

    // hard floor: self-harm gets support, never a roast (no LLM call)
    if (mentions_selfharm(msg)) {
      event.reply("I am dropping the act for a moment — please do not harm yourself. Contact a trusted person right now, or your local helpline (US: 988, UK/IE: Samaritans 116 123, CA: 988). If you may act on it, call emergency services (911 / your local number).");
      return;
    }

    auto now = std::chrono::steady_clock::now();
    bool summoned = contains_dracula(msg);
    bool awake = false;
    auto it = awake_until.find(channelKey);
    if (it != awake_until.end() && now < it->second) awake = true;
    if (!summoned && !awake) return;

    awake_until[channelKey] = now + std::chrono::seconds(activeSeconds);

    if (busyChannels.count(channelKey)) {
      int randIndex = rand() % busyMessages.size();
      event.reply(busyMessages[randIndex]);
      return;
    }
    busyChannels.insert(channelKey);

    auto& history = histories[channelKey];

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
      {"max_tokens", 350}
    };
    bot.channel_typing(event.msg.channel_id);

    std::multimap<std::string, std::string> req_headers;
    if (!api_key.empty())
      req_headers.emplace("Authorization", "Bearer " + api_key);
    req_headers.emplace("x-opencode-session", session_id);
    req_headers.emplace("User-Agent", "DraculaBot/1.0");

    bot.request(ollama_url, dpp::m_post, [&busyChannels, &histories, event, channelKey, messageMemory, userMsg = msg, username = event.msg.author.username](const dpp::http_request_completion_t& response) {
      busyChannels.erase(channelKey);
      if (response.status != 200 || response.body.empty()) {
        dpp::message errMsg = ErrorHandling::logOllamaError(response);
        event.reply(errMsg);
        return;
      }
      try {
        auto result = nlohmann::json::parse(response.body);
        if (result.contains("choices") && !result["choices"].empty()) {
          std::string reply = result["choices"][0]["message"]["content"].get<std::string>();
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
          auto& h = histories[channelKey];
          h.push_back({username, userMsg});
          h.push_back({"Dracula", reply});
          while (h.size() > messageMemory)
            h.pop_front();
        }
      }
      catch (const nlohmann::json::parse_error& e) {
        std::cout << "JSON Parse Error: " << e.what() << std::endl;
        event.reply("Error: Failed to understand response from ollama.");
      }
    }, req_body.dump(), "application/json", req_headers);
  });

  bot.start(dpp::st_wait);
  return 0;
}
