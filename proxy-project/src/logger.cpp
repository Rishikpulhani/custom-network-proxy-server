#include "logger.h"
#include <iostream>
#include <ctime>
#include <iomanip> // For put_time

// Define static members
std::ofstream Logger::log_file;
std::mutex Logger::log_mutex;

void Logger::init(const std::string& filename) {
    // Open file in Append mode (don't overwrite old logs)
    log_file.open(filename, std::ios::app);
    if (!log_file.is_open()) {
        std::cerr << "Error: Could not open log file: " << filename << std::endl;
    }
}

void Logger::log(const std::string& client_ip, const std::string& host, 
                 const std::string& method, const std::string& action) {
    
    // 1. Prepare the data (do this outside the lock to be fast)
    std::string time_str = get_current_time();
    
    // 2. Lock the Mutex (Critical Section)
    std::lock_guard<std::mutex> lock(log_mutex);
    
    if (log_file.is_open()) {
        // Format: [TIME] [IP] [METHOD] [HOST] - [ACTION]
        log_file << "[" << time_str << "] " 
                 << "[" << client_ip << "] " 
                 << method << " " << host 
                 << " - " << action << std::endl;
                 
        // Optional: Also print to screen so you can see it running
        std::cout << "[" << time_str << "] " << action << ": " << host << std::endl;
    }
}

std::string Logger::get_current_time() {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    // Format: YYYY-MM-DD HH:MM:SS
    ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %X");
    return ss.str();
}