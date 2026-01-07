#include "bridge.h"
#include <iostream>
#include <vector>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>      // For getaddrinfo
#include <arpa/inet.h>
#include <fcntl.h>

void Bridge::forward(int client_fd, const HttpRequest& request, const std::string& initial_buffer) {
    
    // 1. Connect to the Target (Upstream)
    int server_fd = connect_to_server(request.host, request.port);
    if (server_fd < 0) {
        std::cerr << "Could not connect to destination: " << request.host << std::endl;
        std::string err = "HTTP/1.1 502 Bad Gateway\r\n\r\nCannot reach destination";
        send(client_fd, err.c_str(), err.size(), 0);
        return;
    }

    // 2. Handle Logic based on Method
    if (request.method == "CONNECT") {
        // HTTPS Tunneling:
        // A. Tell Client "OK, tunnel is open"
        std::string response = "HTTP/1.1 200 Connection Established\r\n\r\n";
        send(client_fd, response.c_str(), response.size(), 0);
        
        // B. Do NOT send 'initial_buffer' to server. 
        // The 'CONNECT' header was for us (the proxy), not Google.
    } else {
        // Standard HTTP (GET, POST, etc.):
        // A. We already read the headers to parse them. We must forward those raw bytes 
        //    to the server so it knows what page to fetch.
        send(server_fd, initial_buffer.c_str(), initial_buffer.size(), 0);
    }

    // 3. Enter the Relay Loop
    relay_data(client_fd, server_fd);

    // 4. Cleanup
    close(server_fd);
}

int Bridge::connect_to_server(const std::string& host, int port) {
    struct addrinfo hints, *res;
    int sockfd;

    // Prepare struct to query DNS
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;       // IPv4
    hints.ai_socktype = SOCK_STREAM; // TCP

    std::string port_str = std::to_string(port);

    // DNS Lookup (Resolve "google.com" -> 142.250.x.x)
    if (getaddrinfo(host.c_str(), port_str.c_str(), &hints, &res) != 0) {
        perror("getaddrinfo failed");
        return -1;
    }

    // Create Socket
    if ((sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol)) < 0) {
        perror("Socket failed");
        freeaddrinfo(res);
        return -1;
    }

    // Connect
    if (connect(sockfd, res->ai_addr, res->ai_addrlen) < 0) {
        perror("Connect failed");
        close(sockfd);
        freeaddrinfo(res);
        return -1;
    }

    freeaddrinfo(res);
    return sockfd;
}

void Bridge::relay_data(int client_fd, int server_fd) {
    fd_set read_fds;
    int max_fd = (client_fd > server_fd) ? client_fd : server_fd;
    char buffer[8192];

    while (true) {
        // Clear the set and add our two sockets
        FD_ZERO(&read_fds);
        FD_SET(client_fd, &read_fds);
        FD_SET(server_fd, &read_fds);

        // Wait for activity on EITHER socket
        // This blocks until data is available
        int activity = select(max_fd + 1, &read_fds, NULL, NULL, NULL);

        if ((activity < 0) && (errno != EINTR)) {
            break; // Error
        }

        // Check if Client sent data
        if (FD_ISSET(client_fd, &read_fds)) {
            int valread = read(client_fd, buffer, sizeof(buffer));
            if (valread <= 0) break; // Client disconnected
            send(server_fd, buffer, valread, 0); // Forward to Server
        }

        // Check if Server sent data
        if (FD_ISSET(server_fd, &read_fds)) {
            int valread = read(server_fd, buffer, sizeof(buffer));
            if (valread <= 0) break; // Server disconnected
            send(client_fd, buffer, valread, 0); // Forward to Client
        }
    }
}