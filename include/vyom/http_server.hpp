#pragma once
#include <string>
namespace vyom {
class HttpServer {
public:
    HttpServer(int port, std::string telegram_status_json);
    int run();
private:
    int port_;
    std::string telegram_status_json_;
};
}
