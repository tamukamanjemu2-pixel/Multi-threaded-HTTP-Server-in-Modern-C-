# Multi-threaded HTTP Server in Modern C++

A lightweight, multi-threaded HTTP/1.1 static file server written in **C++20**.

Built as a portfolio project to demonstrate systems programming, concurrency, and clean modern C++ practices.

## Features

- Multi-threaded architecture using a custom `ThreadPool`
- Serves static files from a `public/` directory
- Path traversal protection
- Graceful shutdown on `Ctrl+C` (SIGINT / SIGTERM)
- Clean separation of concerns (`HttpServer` + `ThreadPool`)
- Modern C++20 (RAII, smart usage of standard library, no raw `new`/`delete`)

## Requirements

- C++20 compatible compiler (Clang / Apple Clang / GCC)
- CMake ≥ 3.16
- macOS, Linux (Windows support not included)

## Build & Run

```bash
mkdir build && cd build
cmake ..
cmake --build .
./http_server
Or open the project in CLion and run it directly.
Then open your browser at:
texthttp://localhost:8080
Project Structure
texthttp-server/
├── include/
│   ├── thread_pool.hpp
│   └── http_server.hpp
├── src/
│   ├── main.cpp
│   ├── thread_pool.cpp
│   └── http_server.cpp
├── public/
│   └── index.html
├── CMakeLists.txt
└── README.md
Design Overview

The main thread only accepts new connections.
Each accepted client socket is handed to a worker thread from the ThreadPool.
The ThreadPool uses a classic work queue protected by a mutex + condition variable.
File serving includes basic security checks against directory traversal.
The server can be stopped cleanly via signal handling.

Possible Future Improvements

HTTP Keep-Alive support
Request logging with timestamps
Simple routing (not only static files)
Configuration file / command-line arguments
Unit tests
Performance benchmarks

License
MIT