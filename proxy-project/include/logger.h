#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>

class Logger {
public:
    // Initialize the logger with a filename
    static void init(const std::string& filename);

    // The main logging function
    // Usage: Logger::log("127.0.0.1", "example.com", "GET", "ALLOWED");
    static void log(const std::string& client_ip, const std::string& host, 
                    const std::string& method, const std::string& action);

private:
    static std::ofstream log_file;
    static std::mutex log_mutex;
    
    // Helper to get current time string
    static std::string get_current_time();
};

#endif // LOGGER_H