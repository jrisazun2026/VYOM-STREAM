#include "vyom/telegram.hpp"

#include <sstream>

namespace vyom {
namespace {
bool present(const std::string& value) noexcept {
    return !value.empty();
}
}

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
        ? "Credentials detected; MTProto and NTgCalls transport is not linked yet."
        : "Set BOT_TOKEN, API_ID, API_HASH, and ASSISTANT_SESSION in the Railway service variables.";
    std::ostringstream out;
    out << "{\"state\":\"" << state
        << "\",\"bot_token_configured\":" << (bot_token_present_ ? "true" : "false")
        << ",\"assistant_configured\":" << (assistant_credentials_present_ ? "true" : "false")
        << ",\"connected\":false,\"detail\":\"" << detail << "\"}";
    return out.str();
}

} // namespace vyom
