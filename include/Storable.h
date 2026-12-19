#ifndef STORABLE_H
#define STORABLE_H
#include <string>
#include <vector>
#include <iostream>
#include "Serializable.h"
#include "Error.h"

// Derived from Serializable: any subclass can be persisted to a file.
class Storable : public Serializable {
protected:
    int id = 0;

    // Helpers shared by all entities for the one-line '|' separated format.
    static std::vector<std::string> split(const std::string& line, char sep = '|');
    static std::string clean(const std::string& field);   // rejects '|' and newlines
public:
    virtual ~Storable() {}
    int getId() const { return id; }
    virtual void fromString(const std::string& line) = 0;

    void save(std::ostream& out) const { out << toString() << '\n'; }
    void load(std::istream& in) {
        std::string line;
        if (std::getline(in, line)) fromString(line);
    }

    friend class Database;
    template <class T> friend class Table;
};

#endif
