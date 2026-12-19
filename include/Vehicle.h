#ifndef VEHICLE_H
#define VEHICLE_H
#include <string>
#include "Storable.h"

class Vehicle : public Storable {
    std::string type;      // Car, Bike or Van
    std::string model;
    std::string regNo;
    int seats = 0;
    double dailyRate = 0;
    bool available = true; // in service and bookable
public:
    Vehicle() {}
    Vehicle(int id, const std::string& type, const std::string& model, const std::string& regNo,
            int seats, double dailyRate, bool available = true);

    std::string toString() const override;
    void fromString(const std::string& line) override;

    const std::string& getType() const { return type; }
    const std::string& getModel() const { return model; }
    const std::string& getRegNo() const { return regNo; }
    int getSeats() const { return seats; }
    double getDailyRate() const { return dailyRate; }
    bool isAvailable() const { return available; }

    void validate() const;   // throws Error (400) on invalid values
};

#endif
