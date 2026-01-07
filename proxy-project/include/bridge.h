#ifndef BRIDGE_H
#define BRIDGE_H

#include <string>
#include "http_parser.h" // Need access to HttpRequest struct

class Bridge {
public:
    // Main entry point to start relaying traffic
    // client_fd: The socket connected to the browser
    // request: The parsed intent (host, port, etc.)
    // initial_buffer: The raw bytes we already read to parse the header (we can't lose these!)
    static void forward(int client_fd, const HttpRequest& request, const std::string& initial_buffer);

private:
    // Connects to the target server
    static int connect_to_server(const std::string& host, int port);

    // The core loop that shuffles data back and forth
    static void relay_data(int client_fd, int server_fd);
};

#endif // BRIDGE_H