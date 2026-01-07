#include "server.h"
#include "http_parser.h"
#include "bridge.h"
#include "logger.h"
#include <iostream>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <cstring>

Server::Server(int port, int thread_pool_size) 
    : port(port), server_fd(-1), stop(false) {
    
    // 1. Initialize Logger and Filter
    Logger::init("proxy.log");
    if (!filter.load_blocklist("blocked_domains.txt")) {
        std::cerr << "Warning: Failed to load blocklist." << std::endl;
    }

    // 2. Setup Socket (Standard TCP setup)
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }
    if (listen(server_fd, 10) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    // 3. LAUNCH THREAD POOL
    // We create 'thread_pool_size' workers that immediately go to sleep
    for(int i = 0; i < thread_pool_size; ++i) {
        workers.emplace_back([this] { this->worker_thread(); });
    }
}

Server::~Server() {
    // 1. Tell all threads to stop
    {
        std::unique_lock<std::mutex> lock(queue_mutex);
        stop = true;
    }
    
    // 2. Wake them all up so they can see the 'stop' flag
    condition.notify_all();
    
    // 3. Wait for them to finish
    for(std::thread &worker : workers) {
        if(worker.joinable())
            worker.join();
    }

    if (server_fd >= 0) close(server_fd);
}

void Server::run() {
    std::cout << "Proxy Server listening on port " << port << " with " << workers.size() << " threads." << std::endl;

    while (true) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_socket = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_socket < 0) {
            perror("Accept failed");
            continue;
        }

        std::string client_ip = inet_ntoa(client_addr.sin_addr);

        // --- NEW DISPATCH LOGIC ---
        // Instead of spawning a thread, we add the task to the queue
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            tasks.push({client_socket, client_ip});
        }
        
        // Wake up ONE worker to handle this new task
        condition.notify_one();
    }
}

void Server::worker_thread() {
    while(true) {
        ClientTask task;

        // 1. Wait for work
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            
            // Sleep until:
            // a) The queue is NOT empty, OR
            // b) We are stopping the server
            condition.wait(lock, [this]{ return !tasks.empty() || stop; });

            if(stop && tasks.empty())
                return; // Exit the thread

            // Get the task
            task = tasks.front();
            tasks.pop();
        } // Lock releases here automatically

        // 2. Do the work
        handle_client(task.socket, task.ip);
    }
}

// ... handle_client implementation remains EXACTLY the same as before ...
void Server::handle_client(int client_socket, std::string client_ip) {
    // Copy the code from our previous Phase 4 implementation here.
    // (Read, Parse, Filter, Bridge::forward)
    // Make sure you copy it fully!
    
    char buffer[8192] = {0};
    int bytes_read = read(client_socket, buffer, sizeof(buffer) - 1);
    if (bytes_read <= 0) {
        close(client_socket);
        return;
    }

    std::string raw_request(buffer, bytes_read);
    HttpParser parser;
    HttpRequest request;
    
    if (parser.parse(raw_request, request)) {
        if (filter.is_blocked(request.host)) {
            Logger::log(client_ip, request.host, request.method, "BLOCKED");
            std::string forbidden = "HTTP/1.1 403 Forbidden\r\nContent-Type: text/plain\r\n\r\nAccess Denied by Proxy";
            send(client_socket, forbidden.c_str(), forbidden.size(), 0);
            close(client_socket);
            return;
        }

        Logger::log(client_ip, request.host, request.method, "ALLOWED");
        Bridge::forward(client_socket, request, raw_request);
    } else {
        std::cerr << "Failed to parse request" << std::endl;
        std::string error = "HTTP/1.1 400 Bad Request\r\n\r\nInvalid Request";
        send(client_socket, error.c_str(), error.size(), 0);
        close(client_socket);
    }
}