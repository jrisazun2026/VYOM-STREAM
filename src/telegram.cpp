#include "vyom/telegram.hpp"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

namespace vyom {
namespace {
using json = nlohmann::json;

bool present(const std::string& value) noexcept {
    return !value.empty();
}

size_t write_body(char* data, size_t size, size_t count, void* target) {
    const size_t bytes = size * count;
    static_cast<std::string*>(target)->append(data, bytes);
    return bytes;
}

bool telegram_post(const std::string& token, const std::string& method,
                   const json& payload, json& response) {
    CURL* curl = curl_easy_init();
    if (curl == nullptr) return false;

    const std::string url = "https://api.telegram.org/bot" + token + "/" + method;
    const std::string body = payload.dump();
    std::string output;
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_body);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &output);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 40L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);

    const CURLcode result = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    if (result != CURLE_OK || status != 200) return false;

    try {
        response = json::parse(output);
        return response.value("ok", false);
    } catch (const std::exception&) {
        return false;
    }
}
} // namespace

struct TelegramUpdate {
    long long chat_id{0};
    std::string text;
};

TelegramConnectionCore::TelegramConnectionCore(const Config& config)
    : bot_token_present_(present(config.bot_token)),
      assistant_credentials_present_(config.api_id > 0 &&
          present(config.api_hash) && present(config.assistant_session)) {}

bool TelegramConnectionCore::credentials_ready() const noexcept {
    return bot_token_present_ && assistant_credentials_present_;
}

std::string TelegramConnectionCore::status_json() const {
    const bool ready = credentials_ready();
    const char* state = !bot_token_present_ || !assistant_credentials_present_
        ? "credentials_missing" : "transport_pending";
    const char* detail = ready
        ? "Bot API commands can run; MTProto and NTgCalls media transport is not linked yet."
        : "Set BOT_TOKEN, API_ID, API_HASH, and ASSISTANT_SESSION in Railway service variables.";
    std::ostringstream out;
    out << "{\"state\":\"" << state
        << "\",\"bot_token_configured\":" << (bot_token_present_ ? "true" : "false")
        << ",\"assistant_configured\":" << (assistant_credentials_present_ ? "true" : "false")
        << ",\"connected\":false,\"detail\":\"" << detail << "\"}";
    return out.str();
}

TelegramBot::TelegramBot(std::string token) : token_(std::move(token)) {}

bool TelegramBot::send_message(long long chat_id, const std::string& text) const {
    json response;
    return telegram_post(token_, "sendMessage",
                         json{{"chat_id", chat_id}, {"text", text},
                              {"disable_web_page_preview", true}}, response);
}

void TelegramBot::handle_update(const TelegramUpdate& update) const {
    std::string command = update.text;
    const auto space = command.find_first_of(" \t\r\n");
    if (space != std::string::npos) command.resize(space);
    const auto mention = command.find('@');
    if (mention != std::string::npos) command.resize(mention);

    if (command == "/start") {
        (void)send_message(update.chat_id,
            "നമസ്കാരം! ഞാൻ VYOM-STREAM ആണ്. Malayalam TV/stream catalogue-ിനും "
            "Telegram Voice Chat playback-ിനുമായി നിർമ്മിക്കുന്ന bot.\n\n"
            "Commands: /help, /ping, /channels, /play, /vplay");
    } else if (command == "/help") {
        (void)send_message(update.chat_id,
            "VYOM-STREAM commands\n"
            "/start - Start the bot\n"
            "/help - Show commands\n"
            "/ping - Check bot response\n"
            "/channels - Show Malayalam channel catalogue\n"
            "/play - Audio playback status\n"
            "/vplay - Video playback status\n\n"
            "Voice Chat streaming is not enabled yet; /play and /vplay will report its status honestly.");
    } else if (command == "/ping") {
        (void)send_message(update.chat_id, "Pong! VYOM-STREAM Bot API is responding. ✅");
    } else if (command == "/channels" || command == "/stations") {
        (void)send_message(update.chat_id,
            "Malayalam channel catalogue:\n"
            "• Surya TV\n• Asianet\n• Kairali TV\n• WE TV\n"
            "• Flowers TV\n• Mazhavil Manorama\n• Amrita TV\n"
            "• DD Malayalam\n• KITE VICTERS\n\n"
            "Stream URLs are not configured yet.");
    } else if (command == "/play" || command == "/vplay") {
        (void)send_message(update.chat_id,
            "Playback is not available yet. Telegram command handling is online, "
            "but the MTProto + NTgCalls Voice Chat transport and media source engine "
            "still need to be integrated. No stream has been started.");
    }
}

void TelegramBot::run() {
    if (token_.empty()) {
        std::cerr << "BOT_TOKEN is missing; Telegram command listener is disabled.\n";
        return;
    }

    (void)curl_global_init(CURL_GLOBAL_DEFAULT);
    std::cout << "Starting VYOM-STREAM Telegram Bot API listener.\n";
    long long offset = 0;
    while (true) {
        json response;
        const bool ok = telegram_post(token_, "getUpdates",
            json{{"offset", offset}, {"timeout", 25},
                 {"allowed_updates", json::array({"message"})}}, response);
        if (!ok) {
            std::cerr << "Telegram getUpdates failed; retrying shortly. Check BOT_TOKEN and network.\n";
            std::this_thread::sleep_for(std::chrono::seconds(5));
            continue;
        }

        try {
            for (const auto& item : response.at("result")) {
                const long long update_id = item.value("update_id", 0LL);
                if (update_id >= offset) offset = update_id + 1;
                if (!item.contains("message") || !item["message"].is_object()) continue;
                const auto& message = item["message"];
                if (!message.contains("chat") || !message["chat"].contains("id") ||
                    !message.contains("text") || !message["text"].is_string()) continue;
                TelegramUpdate update;
                update.chat_id = message["chat"]["id"].get<long long>();
                update.text = message["text"].get<std::string>();
                handle_update(update);
            }
        } catch (const std::exception& error) {
            std::cerr << "Telegram update parsing error: " << error.what() << "\n";
        }
    }
}

} // namespace vyom
