#pragma once
#include <string>
namespace vyom {
struct Config {
    int port{8080};
    int api_id{0};
    std::string log_level{"info"};
    std::string data_dir{"/data"};
    std::string bot_token;
    std::string api_hash;
    std::string assistant_session;
    static Config from_environment();
};
}
