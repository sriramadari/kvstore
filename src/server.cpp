#include "server.h"

#include <iostream>
#include <sstream>
#include <vector>
#include <thread>
#include <stdexcept>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>

Server::Server(int port) : port_(port) {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0)
        throw std::runtime_error("socket() failed");

    // Allow port reuse — avoids "Address already in use" on restart
    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons(port_);

    if (bind(server_fd_, (sockaddr*)&addr, sizeof(addr)) < 0)
        throw std::runtime_error("bind() failed");

    if (listen(server_fd_, 10) < 0)
        throw std::runtime_error("listen() failed");

    std::cout << "[server] Listening on port " << port_ << "\n";
}

Server::~Server() {
    stop();
}

void Server::stop() {
    running_ = false;
    if (server_fd_ >= 0) { close(server_fd_); server_fd_ = -1; }
    store_.shutdown();
}

void Server::run() {
    while (running_) {
        sockaddr_in client_addr{};
        socklen_t   client_len = sizeof(client_addr);

        int client_fd = accept(server_fd_, (sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            if (!running_) break;
            std::cerr << "[server] accept() error\n";
            continue;
        }

        // Each client gets its own thread (simple; fine for interviews)
        std::thread([this, client_fd]() {
            handle_client(client_fd);
            close(client_fd);
        }).detach();
    }
}

void Server::handle_client(int client_fd) {
    char buf[4096];
    std::string leftover;  // handle partial reads across recv() calls

    while (true) {
        ssize_t n = recv(client_fd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;  // client disconnected or error

        buf[n] = '\0';
        leftover += buf;

        // Process all complete lines (\n-delimited)
        size_t pos;
        while ((pos = leftover.find('\n')) != std::string::npos) {
            std::string line = leftover.substr(0, pos);
            leftover.erase(0, pos + 1);

            // Strip \r for Windows telnet clients
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            if (line.empty()) continue;

            std::string response = process_command(line) + "\n";
            send(client_fd, response.c_str(), response.size(), 0);
        }
    }
}

// ─── Command Parser ───────────────────────────────────────────────────────────
// Protocol (text-based, newline-delimited):
//   SET key value [EX seconds]
//   GET key
//   DEL key
//   EXISTS key
//   DBSIZE
//   PING

std::string Server::process_command(const std::string& line) {
    std::istringstream ss(line);
    std::vector<std::string> tokens;
    std::string tok;
    while (ss >> tok) tokens.push_back(tok);

    if (tokens.empty()) return "-ERR empty command";

    std::string cmd = tokens[0];
    // uppercase
    for (auto& c : cmd) c = toupper(c);

    if (cmd == "PING") {
        return "+PONG";
    }
    else if (cmd == "SET") {
        if (tokens.size() < 3)
            return "-ERR SET requires key and value";

        std::optional<int> ttl;
        if (tokens.size() >= 5) {
            std::string flag = tokens[3];
            for (auto& c : flag) c = toupper(c);
            if (flag == "EX") {
                try { ttl = std::stoi(tokens[4]); }
                catch (...) { return "-ERR invalid TTL"; }
            }
        }
        store_.set(tokens[1], tokens[2], ttl);
        return "+OK";
    }
    else if (cmd == "GET") {
        if (tokens.size() < 2) return "-ERR GET requires key";
        auto val = store_.get(tokens[1]);
        return val ? ("$" + *val) : "$nil";
    }
    else if (cmd == "DEL") {
        if (tokens.size() < 2) return "-ERR DEL requires key";
        return store_.del(tokens[1]) ? ":1" : ":0";
    }
    else if (cmd == "EXISTS") {
        if (tokens.size() < 2) return "-ERR EXISTS requires key";
        return store_.exists(tokens[1]) ? ":1" : ":0";
    }
    else if (cmd == "DBSIZE") {
        return ":" + std::to_string(store_.dbsize());
    }

    return "-ERR unknown command '" + tokens[0] + "'";
}
