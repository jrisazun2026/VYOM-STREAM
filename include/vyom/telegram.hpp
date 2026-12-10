#pragma once

#include "vyom/config.hpp"
#include <string>

namespace vyom {

// Reports readiness without pretending that a Telegram call is connected.
class TelegramConnectionCore {
public:
    explicit TelegramConnectionCore(const Config& config);
    [[nodiscard]] std::string status_json() const;
    [[nodiscard]] bool credentials_ready() const noexcept;

private:
    bool bot_token_present_{false};
    bool assistant_credentials_present_{false};
};

// Telegram Bot API command listener. This handles bot commands only;
// Voice Chat media transport remains a separate integration milestone.
class TelegramBot {
public:
    explicit TelegramBot(std::string token);
    void run();

private:
    std::string token_;
    [[nodiscard]] bool send_message(long long chat_id, const std::string& text) const;
    void handle_update(const struct TelegramUpdate& update) const;
};

} // namespace vyom
