#include "server.h"
#include <iostream>
#include <csignal>

static Server* g_server = nullptr;

void signal_handler(int) {
    std::cout << "\n[main] Shutting down...\n";
    if (g_server) g_server->stop();
}

int main(int argc, char* argv[]) {
    int port = 7379;  // default port (not 6379 to avoid Redis conflict)
    if (argc > 1) port = std::stoi(argv[1]);

    std::signal(SIGINT,  signal_handler);
    std::signal(SIGTERM, signal_handler);

    try {
        Server server(port);
        g_server = &server;
        server.run();
    } catch (const std::exception& e) {
        std::cerr << "[fatal] " << e.what() << "\n";
        return 1;
    }
    return 0;
}
