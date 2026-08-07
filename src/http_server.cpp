#include "http_server.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <thread>

namespace {

std::string http_response(int status_code,
                          const std::string& status_text,
                          const std::string& body,
                          const std::string& content_type = "text/html")
{
    std::ostringstream oss;
    oss << "HTTP/1.1 " << status_code << " " << status_text << "\r\n"
        << "Content-Type: " << content_type << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << body;
    return oss.str();
}

std::string get_content_type(const fs::path& path)
{
    auto ext = path.extension().string();
    if (ext == ".html" || ext == ".htm") return "text/html";
    if (ext == ".css")  return "text/css";
    if (ext == ".js")   return "application/javascript";
    if (ext == ".png")  return "image/png";
    if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
    if (ext == ".svg")  return "image/svg+xml";
    if (ext == ".json") return "application/json";
    if (ext == ".txt")  return "text/plain";
    return "application/octet-stream";
}

bool is_safe_path(const fs::path& requested, const fs::path& base)
{
    auto canonical_requested = fs::weakly_canonical(base / requested);
    auto canonical_base = fs::weakly_canonical(base);
    return canonical_requested.string().starts_with(canonical_base.string());
}

} // anonymous namespace

HttpServer::HttpServer(int port, const fs::path& public_dir, size_t num_threads)
    : port_(port)
    , public_dir_(public_dir)
    , pool_(num_threads > 0 ? num_threads : std::thread::hardware_concurrency())
{
}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::start() {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        throw std::runtime_error("socket() failed");
    }

    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(static_cast<uint16_t>(port_));

    if (bind(server_fd_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        close(server_fd_);
        throw std::runtime_error("bind() failed");
    }

    if (listen(server_fd_, 128) < 0) {
        close(server_fd_);
        throw std::runtime_error("listen() failed");
    }

    running_ = true;

    std::cout << "HTTP server started on http://localhost:" << port_ << "\n";
    std::cout << "Serving files from: " << public_dir_ << "\n";
    std::cout << "Worker threads: " << std::thread::hardware_concurrency() << "\n";

    accept_loop();
}

void HttpServer::stop() {
    if (!running_.exchange(false)) {
        return;
    }

    if (server_fd_ >= 0) {
        close(server_fd_);
        server_fd_ = -1;
    }

    std::cout << "\nServer stopped.\n";
}

void HttpServer::accept_loop() {
    while (running_) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);

        int client_fd = accept(server_fd_, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
        if (client_fd < 0) {
            if (running_) {
                std::cerr << "accept() failed\n";
            }
            continue;
        }

        pool_.enqueue([this, client_fd]() {
            handle_client(client_fd);
        });
    }
}

void HttpServer::handle_client(int client_fd) {
    constexpr size_t BUFFER_SIZE = 8192;
    char buffer[BUFFER_SIZE]{};
    ssize_t bytes_read = read(client_fd, buffer, BUFFER_SIZE - 1);

    if (bytes_read <= 0) {
        close(client_fd);
        return;
    }

    std::string request(buffer, static_cast<size_t>(bytes_read));

    std::istringstream request_stream(request);
    std::string method, path, version;
    request_stream >> method >> path >> version;

    std::cout << "[" << std::this_thread::get_id() << "] "
              << method << " " << path << "\n";

    if (method != "GET") {
        auto response = http_response(405, "Method Not Allowed",
                                      "<h1>405 Method Not Allowed</h1>");
        write(client_fd, response.data(), response.size());
        close(client_fd);
        return;
    }

    if (path == "/") {
        path = "/index.html";
    }

    if (!path.empty() && path[0] == '/') {
        path = path.substr(1);
    }

    fs::path file_path = public_dir_ / path;

    if (!is_safe_path(path, public_dir_) ||
        !fs::exists(file_path) ||
        !fs::is_regular_file(file_path))
    {
        auto response = http_response(404, "Not Found", "<h1>404 Not Found</h1>");
        write(client_fd, response.data(), response.size());
        close(client_fd);
        return;
    }

    std::ifstream file(file_path, std::ios::binary);
    if (!file) {
        auto response = http_response(500, "Internal Server Error",
                                      "<h1>500 Internal Server Error</h1>");
        write(client_fd, response.data(), response.size());
        close(client_fd);
        return;
    }

    std::ostringstream content;
    content << file.rdbuf();
    std::string body = content.str();

    auto response = http_response(200, "OK", body, get_content_type(file_path));
    write(client_fd, response.data(), response.size());
    close(client_fd);
}