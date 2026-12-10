#include "vyom/config.hpp"
#include <cstdlib>
#include <iostream>
#include <stdexcept>
namespace vyom {
namespace {
std::string env_or(const char* key, const char* fallback) {
    const char* value = std::getenv(key);
    return value != nullptr && *value != '\0' ? value : fallback;
}
int parse_integer(const std::string& value, int fallback, const char* label) {
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(value, &consumed);
        if (consumed != value.size() || parsed < 0) throw std::invalid_argument("invalid integer");
        return parsed;
    } catch (const std::exception&) {
        std::cerr << "Invalid " << label << "; using " << fallback << "\n";
        return fallback;
    }
}
int parse_port(const std::string& value) {
    const int parsed = parse_integer(value, 8080, "PORT");
    if (parsed < 1 || parsed > 65535) {
        std::cerr << "Invalid PORT; using 8080\n";
        return 8080;
    }
    return parsed;
}
}
Config Config::from_environment() {
    Config c;
    c.port = parse_port(env_or("PORT", "8080"));
    c.api_id = parse_integer(env_or("API_ID", "0"), 0, "API_ID");
    c.log_level = env_or("LOG_LEVEL", "info");
    c.data_dir = env_or("DATA_DIR", "/data");
    c.bot_token = env_or("BOT_TOKEN", "");
    c.api_hash = env_or("API_HASH", "");
    c.assistant_session = env_or("ASSISTANT_SESSION", "");
    return c;
}
}
