#ifndef SERIALIZABLE_H
#define SERIALIZABLE_H
#include <string>

// Abstract base class: any derived class can convert itself to a string.
class Serializable {
public:
    virtual std::string toString() const = 0;   // pure virtual
    virtual ~Serializable() {}
};

#endif
