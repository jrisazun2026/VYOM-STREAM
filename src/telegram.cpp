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

size_t write_body(char* data, size_t size, size_t count, void* target) {
    const size_t bytes = size * count;
    static_cast<std::string*>(target)->append(data, bytes);
    return bytes;
}

bool post_json(const std::string& url, const json& payload, json& response,
               long timeout_seconds = 40L) {
    CURL* curl = curl_easy_init();
    if (curl == nullptr) return false;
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
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 3L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeout_seconds);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    const CURLcode result = curl_easy_perform(curl);
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    if (result != CURLE_OK) {
        std::cerr << "HTTP transport error: " << curl_easy_strerror(result) << "\\n";
        return false;
    }
    try {
        // Parse Telegram/Python error bodies even for non-2xx HTTP responses
        // so the caller can log the actual API error instead of a generic one.
        response = json::parse(output);
        return status >= 200 && status < 300 && response.value("ok", false);
    } catch (const std::exception&) {
        return false;
    }
}

bool telegram_post(const std::string& token, const std::string& method,
                   const json& payload, json& response) {
    return post_json("https://api.telegram.org/bot" + token + "/" + method,
                     payload, response);
}

std::string bridge_error(const json& response) {
    if (response.contains("error") && response["error"].is_string())
        return response["error"].get<std::string>();
    return "Playback bridge is not ready. Check assistant session and Railway logs.";
}
} // namespace

struct TelegramUpdate {
    long long chat_id{0};
    std::string text;
};

TelegramConnectionCore::TelegramConnectionCore(const Config& config)
    : bot_token_present_(!config.bot_token.empty()),
      assistant_credentials_present_(config.api_id > 0 &&
          !config.api_hash.empty() && !config.assistant_session.empty()) {}

bool TelegramConnectionCore::credentials_ready() const noexcept {
    return bot_token_present_ && assistant_credentials_present_;
}

std::string TelegramConnectionCore::status_json() const {
    const bool ready = credentials_ready();
    const char* state = !bot_token_present_ || !assistant_credentials_present_
        ? "credentials_missing" : "bridge_starting";
    const char* detail = ready
        ? "Bot API command listener and Pyrogram/NTgCalls bridge are configured."
        : "Set BOT_TOKEN, API_ID, API_HASH, and ASSISTANT_SESSION in Railway variables.";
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
    std::string command_line = update.text;
    const auto first = command_line.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return;
    command_line.erase(0, first);
    const auto command_end = command_line.find_first_of(" \t\r\n");
    std::string command = command_line.substr(0, command_end);
    const auto mention = command.find('@');
    if (mention != std::string::npos) command.resize(mention);
    std::string argument;
    if (command_end != std::string::npos) {
        const auto arg_start = command_line.find_first_not_of(" \t\r\n", command_end);
        if (arg_start != std::string::npos) argument = command_line.substr(arg_start);
    }

    if (command == "/start") {
        (void)send_message(update.chat_id,
            "നമസ്കാരം! ഞാൻ VYOM-STREAM ആണ്. Malayalam TV/stream catalogue-ിനും "
            "Telegram Voice Chat playback-ിനുമായി നിർമ്മിക്കുന്ന bot.\n\n"
            "Commands: /help, /ping, /channels, /play, /vplay, /pause, /resume, /stop");
    } else if (command == "/help") {
        (void)send_message(update.chat_id,
            "VYOM-STREAM commands\n"
            "/start - Start the bot\n/help - Show commands\n/ping - Check bot\n"
            "/channels - Malayalam channel catalogue\n"
            "/play URL - Play audio in the active Voice Chat\n"
            "/vplay URL - Play audio/video in the active Voice Chat\n"
            "/pause - Pause playback\n/resume - Resume playback\n/stop - Leave Voice Chat");
    } else if (command == "/ping") {
        (void)send_message(update.chat_id, "Pong! VYOM-STREAM Bot API is responding. ✅");
    } else if (command == "/channels" || command == "/stations") {
        (void)send_message(update.chat_id,
            "Malayalam channel catalogue:\n"
            "• Surya TV\n• Asianet\n• Kairali TV\n• WE TV\n"
            "• Flowers TV\n• Mazhavil Manorama\n• Amrita TV\n"
            "• DD Malayalam\n• KITE VICTERS\n\n"
            "Use /play STREAM_URL or /vplay STREAM_URL when a stream URL is available.");
    } else if (command == "/play" || command == "/vplay") {
        if (argument.empty()) {
            (void)send_message(update.chat_id, "Usage: " + command + " https://stream-url");
            return;
        }
        json response;
        const bool ok = post_json("http://127.0.0.1:8090/play",
            json{{"chat_id", update.chat_id}, {"source", argument},
                 {"video", command == "/vplay"}}, response, 90L);
        (void)send_message(update.chat_id, ok
            ? (command == "/vplay" ? "Video playback request accepted. 🎬" : "Audio playback request accepted. 🎵")
            : "Playback failed: " + bridge_error(response));
    } else if (command == "/stop" || command == "/pause" || command == "/resume") {
        const std::string action = command.substr(1);
        json response;
        const bool ok = post_json("http://127.0.0.1:8090/" + action,
            json{{"chat_id", update.chat_id}}, response);
        (void)send_message(update.chat_id, ok
            ? action + " request accepted."
            : action + " failed: " + bridge_error(response));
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
            std::cerr << "Telegram getUpdates failed; retrying shortly. Check BOT_TOKEN and webhook status.\n";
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
