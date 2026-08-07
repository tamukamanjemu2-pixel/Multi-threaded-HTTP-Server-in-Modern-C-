#include "http_server.hpp"
#include <iostream>
#include <csignal>
#include <atomic>

namespace {
    std::atomic<HttpServer*> g_server{nullptr};

    void signal_handler(int) {
        if (auto* server = g_server.load()) {
            server->stop();
        }
    }
}

int main() {
    try {
        HttpServer server(8080, "public");
        g_server = &server;

        // Handle Ctrl+C cleanly
        std::signal(SIGINT, signal_handler);
        std::signal(SIGTERM, signal_handler);

        server.start();
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}