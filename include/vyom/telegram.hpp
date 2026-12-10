#pragma once

#include "vyom/config.hpp"
#include <string>

namespace vyom {

// Reports readiness without pretending that a Telegram call is connected.
// The MTProto + NTgCalls transport is a separate integration milestone.
class TelegramConnectionCore {
public:
    explicit TelegramConnectionCore(const Config& config);
    [[nodiscard]] std::string status_json() const;
    [[nodiscard]] bool credentials_ready() const noexcept;

private:
    bool bot_token_present_{false};
    bool assistant_credentials_present_{false};
};

} // namespace vyom
