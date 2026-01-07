#include "server.h"
#include <iostream>

int main() {
    // You can change the port here later via command line args
    int port = 8080; 

    try {
        Server server(port);
        server.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}