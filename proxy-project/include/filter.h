#ifndef FILTER_H
#define FILTER_H

#include <string>
#include <unordered_set>
#include <fstream>
#include <iostream>

class Filter {
public:
    // Load domains from file into memory
    bool load_blocklist(const std::string& filename);

    // Check if a host is blocked
    bool is_blocked(const std::string& host);

private:
    std::unordered_set<std::string> blocked_domains;
};

#endif // FILTER_H