#include "filter.h"
#include <algorithm> // for transform

bool Filter::load_blocklist(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Warning: Could not open blocklist: " << filename << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        // Trim whitespace (simple version)
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);

        if (line.empty() || line[0] == '#') continue;

        // Store domains efficiently
        blocked_domains.insert(line);
    }
    
    std::cout << "Loaded " << blocked_domains.size() << " blocked domains." << std::endl;
    return true;
}

bool Filter::is_blocked(const std::string& host) {
    // 1. Exact match check (e.g., "tiktok.com")
    if (blocked_domains.count(host)) return true;

    // 2. Subdomain check (optional but good)
    // If blocked is "example.com", we should block "api.example.com"
    // (This is a simplified check; usually you check suffixes)
    
    return false;
}