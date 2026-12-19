#ifndef ERROR_H
#define ERROR_H
#include <string>

// Custom exception class carrying a message and an HTTP-style code.
class Error {
    std::string message;
    int code;
public:
    Error(const std::string& m, int c = 400) : message(m), code(c) {}
    const std::string& what() const { return message; }
    int getCode() const { return code; }
};

#endif
