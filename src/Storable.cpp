#include "Storable.h"

std::vector<std::string> Storable::split(const std::string& line, char sep) {
    std::vector<std::string> parts;
    std::string cur;
    for (char c : line) {
        if (c == sep) { parts.push_back(cur); cur.clear(); }
        else if (c != '\r') cur += c;
    }
    parts.push_back(cur);
    return parts;
}

std::string Storable::clean(const std::string& field) {
    size_t b = field.find_first_not_of(" \t");
    size_t e = field.find_last_not_of(" \t");
    std::string s = (b == std::string::npos) ? "" : field.substr(b, e - b + 1);
    if (s.find('|') != std::string::npos || s.find('\n') != std::string::npos)
        throw Error("Fields cannot contain the '|' character or line breaks", 400);
    return s;
}
