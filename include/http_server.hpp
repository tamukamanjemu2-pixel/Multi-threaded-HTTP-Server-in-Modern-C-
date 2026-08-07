#pragma once

#include "thread_pool.hpp"
#include <filesystem>
#include <string>
#include <atomic>

namespace fs = std::filesystem;

class HttpServer {
public:
    HttpServer(int port, const fs::path& public_dir, size_t num_threads = 0);
    ~HttpServer();

    void start();
    void stop();

    // Non-copyable
    HttpServer(const HttpServer&) = delete;
    HttpServer& operator=(const HttpServer&) = delete;

private:
    void accept_loop();
    void handle_client(int client_fd);

    int port_;
    fs::path public_dir_;
    int server_fd_ = -1;
    ThreadPool pool_;
    std::atomic<bool> running_{false};
};