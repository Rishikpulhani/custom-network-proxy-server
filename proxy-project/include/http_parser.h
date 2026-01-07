#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <string>
#include <iostream>

struct HttpRequest {
    std::string method;   // GET, POST, CONNECT
    std::string host;     // example.com
    int port;             // 80 or 443
    std::string path;     // /index.html
    std::string version;  // HTTP/1.1
    std::string headers;  // The full header block (for forwarding later)
};

class HttpParser {
public:
    // Returns true if parsing was successful
    bool parse(const std::string& raw_request, HttpRequest& request);

private:
    void parse_request_line(const std::string& line, HttpRequest& request);
    void parse_headers(const std::string& header_block, HttpRequest& request);
};

#endif // HTTP_PARSER_H