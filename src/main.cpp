#include "vyom/config.hpp"
#include "vyom/http_server.hpp"
#include "vyom/telegram.hpp"

#include <iostream>
#include <thread>

int main() {
    const auto config = vyom::Config::from_environment();
    const vyom::TelegramConnectionCore telegram_status(config);
    std::cout << "Starting VYOM-STREAM C++ service.\n";
    std::cout << "Log level: " << config.log_level << "\n";
    std::cout << "DATA_DIR configured: " << config.data_dir << "\n";
    std::cout << "Telegram bot token configured: "
              << (!config.bot_token.empty() ? "yes" : "no") << "\n";

    static vyom::TelegramBot bot(config.bot_token);
    std::thread([]() { bot.run(); }).detach();

    vyom::HttpServer server(config.port, telegram_status.status_json());
    return server.run();
}
