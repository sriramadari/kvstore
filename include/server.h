#pragma once

#include "kvstore.h"
#include <string>
#include <atomic>

class Server {
public:
    explicit Server(int port);
    ~Server();

    void run();
    void stop();

private:
    int port_;
    int server_fd_{-1};
    std::atomic<bool> running_{true};
    KVStore store_;

    void handle_client(int client_fd);
    std::string process_command(const std::string& line);
};
