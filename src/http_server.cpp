#include "vyom/http_server.hpp"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>

namespace vyom {
HttpServer::HttpServer(int port, std::string telegram_status_json)
    : port_(port), telegram_status_json_(std::move(telegram_status_json)) {}

int HttpServer::run() {
    const int server_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { std::cerr << "socket creation failed\n"; return 1; }
    int reuse = 1;
    (void)::setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<std::uint16_t>(port_));
    if (::bind(server_fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "bind failed on port " << port_ << "\n";
        ::close(server_fd);
        return 1;
    }
    if (::listen(server_fd, 16) < 0) {
        std::cerr << "listen failed\n";
        ::close(server_fd);
        return 1;
    }
    std::cout << "VYOM-STREAM health endpoint listening on 0.0.0.0:" << port_ << "\n";
    for (;;) {
        sockaddr_in peer{};
        socklen_t peer_len = sizeof(peer);
        const int client = ::accept(server_fd, reinterpret_cast<sockaddr*>(&peer), &peer_len);
        if (client < 0) continue;
        char buffer[2048]{};
        const ssize_t n = ::recv(client, buffer, sizeof(buffer) - 1, 0);
        const std::string req = n > 0 ? std::string(buffer) : std::string{};
        const bool health = req.rfind("GET /health ", 0) == 0;
        const bool root = req.rfind("GET / ", 0) == 0;
        const int code = (health || root) ? 200 : 404;
        const std::string body = health
            ? "{\"status\":\"ok\",\"service\":\"VYOM-STREAM\",\"telegram\":" + telegram_status_json_ + "}"
            : (root ? "VYOM-STREAM C++ service is running. See /health.\n" : "Not Found\n");
        const std::string response = "HTTP/1.1 " + std::to_string(code) + (code == 200 ? " OK\r\n" : " Not Found\r\n")
            + "Content-Type: " + (health ? "application/json" : "text/plain") + "\r\n"
            + "Content-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
        (void)::send(client, response.data(), response.size(), 0);
        ::close(client);
    }
    ::close(server_fd);
    return 0;
}
}
