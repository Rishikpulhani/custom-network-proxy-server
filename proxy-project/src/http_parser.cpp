#include "http_parser.h"
#include <sstream>
#include <algorithm> // for find

bool HttpParser::parse(const std::string& raw_request, HttpRequest& request) {
    if (raw_request.empty()) return false;

    // 1. Split headers from body (if any)
    // HTTP headers end with \r\n\r\n (Double CRLF)
    size_t header_end = raw_request.find("\r\n\r\n");
    if (header_end == std::string::npos) return false; // Incomplete request

    std::string header_block = raw_request.substr(0, header_end);
    
    // 2. Extract the Request Line (First line)
    size_t line_end = header_block.find("\r\n");
    if (line_end == std::string::npos) return false;

    std::string request_line = header_block.substr(0, line_end);
    parse_request_line(request_line, request);

    // 3. Parse Headers (to find Host if needed)
    // We pass the rest of the block starting after the first line
    parse_headers(header_block.substr(line_end + 2), request);

    return true;
}

void HttpParser::parse_request_line(const std::string& line, HttpRequest& request) {
    std::stringstream ss(line);
    std::string url;
    
    // Format: METHOD URL VERSION
    ss >> request.method >> url >> request.version;

    // CASE A: CONNECT method (e.g., CONNECT google.com:443)
    if (request.method == "CONNECT") {
        size_t colon = url.find(':');
        if (colon != std::string::npos) {
            request.host = url.substr(0, colon);
            request.port = std::stoi(url.substr(colon + 1));
        } else {
            request.host = url;
            request.port = 443;
        }
        request.path = ""; // No path in CONNECT
        return;
    }

    // CASE B: Absolute URL (e.g., http://example.com/path)
    // Proxies usually receive this format.
    size_t protocol_pos = url.find("://");
    if (protocol_pos != std::string::npos) {
        // Skip "http://" (7 chars)
        std::string no_proto = url.substr(protocol_pos + 3);
        
        // Find end of host (start of path)
        size_t path_start = no_proto.find('/');
        std::string host_port;

        if (path_start == std::string::npos) {
            host_port = no_proto;
            request.path = "/";
        } else {
            host_port = no_proto.substr(0, path_start);
            request.path = no_proto.substr(path_start);
        }

        // Check for Port in Host (example.com:8080)
        size_t colon = host_port.find(':');
        if (colon != std::string::npos) {
            request.host = host_port.substr(0, colon);
            request.port = std::stoi(host_port.substr(colon + 1));
        } else {
            request.host = host_port;
            request.port = 80; // Default HTTP port
        }
    } 
    // CASE C: Relative URL (e.g., /index.html)
    else {
        request.path = url;
        request.port = 80; 
        // Host will be empty here; we must find it in the headers
    }
}

void HttpParser::parse_headers(const std::string& header_block, HttpRequest& request) {
    std::stringstream ss(header_block);
    std::string line;
    
    while (std::getline(ss, line) && line != "\r") {
        // Remove \r at end if present
        if (!line.empty() && line.back() == '\r') line.pop_back();

        // Look for "Host:" header
        if (line.rfind("Host:", 0) == 0) { // Starts with Host:
            size_t val_start = line.find_first_not_of(" ", 5);
            std::string host_val = line.substr(val_start);

            // Check if port is included in Host header (example.com:8080)
            size_t colon = host_val.find(':');
            if (colon != std::string::npos) {
                request.host = host_val.substr(0, colon);
                // Only overwrite port if it wasn't set by the URL line
                if (request.method != "CONNECT" && request.host.empty()) {
                    request.port = std::stoi(host_val.substr(colon + 1));
                }
            } else {
                if (request.host.empty()) request.host = host_val;
            }
        }
    }
}