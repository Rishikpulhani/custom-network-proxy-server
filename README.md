# Custom C++ HTTP/HTTPS Proxy Server

A high-performance, multi-threaded network proxy server implemented in C++ from scratch using POSIX sockets. This project demonstrates core systems programming concepts including socket programming, thread-pool concurrency, HTTP protocol parsing, and traffic filtering.

**VIDEO LINK: https://vimeo.com/1152199953?share=copy&fl=sv&fe=ci**

## 🚀 Features

* **HTTP Forwarding**: Parses and forwards standard HTTP GET/POST requests.
* **HTTPS Tunneling**: Supports the `CONNECT` method to create opaque tunnels for secure SSL/TLS traffic.
* **Thread Pool Architecture**: Uses a configurable thread pool (default: 10 threads) to handle concurrent clients efficiently without resource exhaustion.
* **Domain Filtering**: Blocks access to specific domains/IPs listed in a configuration file (`blocked_domains.txt`).
* **Thread-Safe Logging**: Records detailed access logs (Timestamp, Client IP, Request, Action) to `proxy.log`.
* **Resilient I/O**: Uses `select()` for non-blocking I/O multiplexing during data relay.

---

## 🛠️ Requirements

* **OS**: Linux (Ubuntu/Debian) or Windows Subsystem for Linux (WSL).
* **Compiler**: `g++` with support for C++17.
* **Build Tool**: `make`.
* **Tools**: `curl` (for testing).

### Install Dependencies (Ubuntu/WSL)
```bash
sudo apt update
sudo apt install build-essential gdb curl net-tools
🏗️ Build & Run
1. Compilation
Navigate to the project root and run make. This compiles all source files in src/ and links them into the proxy_server executable.

Bash

make
2. Start the Server
Run the executable. By default, it listens on port 8080.

Bash

./proxy_server
Expected Output:

Plaintext

Loaded 3 blocked domains.
Proxy Server listening on port 8080 with 10 threads.
🧪 Testing the Proxy
You can test the server using curl or a web browser.

Method 1: Command Line (Curl)
1. Test Standard HTTP (Forwarding)

Bash

curl -v -x http://localhost:8080 [http://example.com](http://example.com)
Success: You should see the HTML source of example.com.

2. Test HTTPS (Tunneling)

Bash

curl -v -x http://localhost:8080 [https://google.com](https://google.com)
Success: You should see the HTML source of Google (via SSL tunnel).

3. Test Blocking (Filtering) First, ensure tiktok.com is in your blocked_domains.txt.

Bash

curl -v -x http://localhost:8080 [http://tiktok.com](http://tiktok.com)
Success: You should receive a 403 Forbidden error.

Method 2: Web Browser (Windows/Linux)
Open your OS Network Settings or Browser Settings.

Search for Proxy.

Set IP to 127.0.0.1 and Port to 8080.

Save and browse the web. Check your terminal to see the logs scrolling in real-time.

⚙️ Configuration
Blocklist (blocked_domains.txt)
Create or edit this file in the project root to define forbidden domains. Lines starting with # are comments.

Plaintext

# blocked_domains.txt
tiktok.com
malicious-site.org
facebook.com
192.168.1.100
📂 Project Structure
Plaintext

proxy-project/
├── Makefile                # Build automation script
├── blocked_domains.txt     # Configuration for domain blocking
├── proxy.log               # Runtime access logs (auto-generated)
├── src/
│   ├── main.cpp            # Entry point
│   ├── server.cpp          # Server class & Thread Pool implementation
│   ├── bridge.cpp          # Connection handling & Data relay (select loop)
│   ├── http_parser.cpp     # HTTP Request parsing logic
│   ├── filter.cpp          # Domain blocking logic
│   └── logger.cpp          # Thread-safe file logging
└── include/
    ├── server.h
    ├── bridge.h
    ├── http_parser.h
    ├── filter.h
    └── logger.h
📝 Design Document
1. Architecture Overview
The system utilizes a Multi-threaded Server model.

Listener: The main thread sits in an infinite loop on accept().

Dispatcher: Incoming sockets are pushed into a synchronized std::queue.

Worker Threads: A fixed pool of threads (default: 10) sleep on a condition_variable. When a task arrives, one worker wakes up, pops the socket, and processes the request.

2. Request Processing Flow
Parse: The worker reads the initial request bytes and uses HttpParser to extract the Method, Host, and Port.

Filter: The Host is checked against the Filter hash set (O(1) complexity). If blocked, a 403 Forbidden response is sent immediately.

Bridge:

If HTTP: A connection is opened to the upstream server. The initial request is forwarded, and a bi-directional relay loop begins.

If HTTPS (CONNECT): A TCP connection is opened to the target. A 200 Connection Established is sent to the client. The relay loop begins, passing encrypted bytes blindly.

3. Concurrency Rationale
We chose a Thread Pool over Thread-per-Connection to ensure stability.

Resource Control: Prevents memory exhaustion during traffic spikes (e.g., DoS attacks).

Performance: Reduces the OS overhead of constantly creating and destroying threads.

4. Logging Strategy
A singleton Logger class is used. It employs a std::mutex to ensure that multiple worker threads can write to proxy.log simultaneously without causing data races or garbled output.


