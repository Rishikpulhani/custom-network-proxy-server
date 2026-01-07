#ifndef SERVER_H
#define SERVER_H

#include <string>
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include "filter.h"

// A simple structure to hold the job details
struct ClientTask {
    int socket;
    std::string ip;
};

class Server {
public:
    Server(int port, int thread_pool_size = 10); // Added pool size arg
    ~Server();
    void run();

private:
    int port;
    int server_fd;
    Filter filter;

    // --- Thread Pool Components ---
    std::vector<std::thread> workers;          // The fixed threads
    std::queue<ClientTask> tasks;              // The waiting line
    std::mutex queue_mutex;                    // Protects the queue
    std::condition_variable condition;         // Wakes up workers
    bool stop;                                 // Flag to shut down

    void worker_thread();                      // The loop every worker runs
    void handle_client(int client_socket, std::string client_ip);
};

#endif // SERVER_H