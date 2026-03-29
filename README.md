# 🚀 High-Performance C++ Epoll Reactor Server

![C++](https://img.shields.io/badge/C++-11%2B-blue.svg)
![Linux](https://img.shields.io/badge/OS-Linux-orange.svg)
![Epoll](https://img.shields.io/badge/Network-Epoll-brightgreen.svg)
![License](https://img.shields.io/badge/License-MIT-green.svg)

A high-performance, robust, and highly concurrent HTTP web server built from scratch using C++11 and Linux native `epoll`. 

This project is not just a simple web server; it is a deep dive into Linux network programming, demonstrating how to build a production-grade Reactor architecture capable of handling extreme concurrency, defending against malicious attacks, and safely managing memory in a multi-threaded environment.

## ✨ Core Architecture & Features

* **Advanced I/O Multiplexing:** Utilizes `epoll` in **Edge Triggered (ET)** mode combined with non-blocking I/O to squeeze out maximum CPU performance.
* **Concurrency Safety (`EPOLLONESHOT`):** Ensures that any single file descriptor is strictly processed by only one worker thread at a time, eliminating race conditions at the I/O layer.
* **Zero-Copy HTTP Parsing:** Implements $O(N)$ naked-pointer string matching (`std::search`) for HTTP boundary detection, bypassing expensive `std::string` allocations and copies.
* **Buffer Injection:** Business logic directly appends to the underlying send buffer, eliminating large temporary string constructions.
* **$O(\log N)$ Min-Heap Timer:** A custom-built, thread-safe Min-Heap timer efficiently manages idle connections, replacing $O(N)$ polling bottlenecks.
* **Lock-Free Asynchronous Wakeup:** Uses `eventfd` to elegantly decouple the timeout-checking thread and worker threads from the main Epoll event loop.

## 🛡️ Enterprise-Grade Defenses

1. **Anti-ABA Generation Mechanism:** Assigns a monotonically increasing "generation ID" to each connection. This mathematically guarantees that recycled file descriptors (FDs) are never accidentally killed by delayed timeout events.
2. **Use-After-Free (UAF) Protection:** Employs `std::shared_ptr` to manage `Connection` lifecycles across threads, ensuring memory is only freed when all workers have dropped their references.
3. **Slowloris Attack Defense:** Implements a strict 10MB physical high-water mark on the user-space receive buffer, immediately severing connections that attempt to hoard memory with slow, incomplete requests.
4. **Early Circuit Breaking (`has_error`):** Short-circuits expensive business logic parsing the moment a socket write/read fails, saving crucial CPU cycles.

## 📊 Benchmarks

Tested on a local machine using ApacheBench (`ab`). The server demonstrates rock-solid stability with **0 failed requests** under extreme pressure.

### 1. I/O Bound Test (Static GET Request)
Fetching a 1.6KB static HTML page with 1,000 concurrent clients sending 100,000 requests.
* **Concurrency Level:** 1000
* **Total Requests:** 100,000
* **Failed Requests:** 0
* **Requests per second (QPS):** `4375.77 [#/sec]`
* **Time per request (Median):** `53 ms`

### 2. CPU Bound Test (Dynamic POST Request)
Simulating form submissions that require string parsing, type conversion, mathematical calculations, and dynamic HTML rendering.
* **Concurrency Level:** 1000
* **Total Requests:** 50,000
* **Failed Requests:** 0
* **Requests per second (QPS):** `2259.22 [#/sec]`
* **Time per request (Median):** `518 ms`

*(Note: The system flawlessly handled queue backlogs under massive instant concurrency without any OOM or Segmentation Faults, proving the resilience of the task-yielding and connection-management mechanics).*

## 🛠️ Build and Run

### Prerequisites
* Linux OS
* GCC / G++ (Supports C++11 or higher)
* Make

### Compilation
```bash
# Clone the repository
git clone [https://github.com/yourusername/epoll-reactor-server.git](https://github.com/yourusername/epoll-reactor-server.git)
cd epoll-reactor-server

# Build the server
make
