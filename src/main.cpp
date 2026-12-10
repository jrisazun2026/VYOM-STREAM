#include "vyom/config.hpp"
#include "vyom/http_server.hpp"
#include "vyom/telegram.hpp"
#include <iostream>

int main() {
    const auto config = vyom::Config::from_environment();
    const vyom::TelegramConnectionCore telegram(config);
    std::cout << "Starting VYOM-STREAM C++ service.\n";
    std::cout << "Log level: " << config.log_level << "\n";
    std::cout << "DATA_DIR configured: " << config.data_dir << "\n";
    std::cout << "Telegram credentials ready: "
              << (telegram.credentials_ready() ? "yes" : "no") << "\n";
    vyom::HttpServer server(config.port, telegram.status_json());
    return server.run();
}
