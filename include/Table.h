#ifndef TABLE_H
#define TABLE_H
#include <vector>
#include <type_traits>
#include "Storable.h"
#include "Error.h"

// Generic container for records of any Storable-derived type.
template <class T>
class Table {
    static_assert(std::is_base_of<Storable, T>::value, "T must be derived from Storable");
    std::vector<T> records;
public:
    // Read-only indexed access: callers can never modify a stored record directly.
    const T& operator[](size_t i) const {
        if (i >= records.size()) throw Error("Record index out of range", 500);
        return records[i];
    }
    void add(const T& item) { records.push_back(item); }
    void update(size_t i, const T& item) {
        if (i >= records.size()) throw Error("Record index out of range", 500);
        records[i] = item;
    }
    void remove(size_t i) {
        if (i >= records.size()) throw Error("Record index out of range", 500);
        records.erase(records.begin() + i);
    }
    size_t size() const { return records.size(); }

    // Position of the record with the given id, or -1.
    long indexOf(int id) const {
        for (size_t i = 0; i < records.size(); ++i)
            if (records[i].getId() == id) return (long)i;
        return -1;
    }
    int nextId() const {
        int m = 0;
        for (const T& r : records) if (r.getId() > m) m = r.getId();
        return m + 1;
    }

    friend class Database;
};

#endif
