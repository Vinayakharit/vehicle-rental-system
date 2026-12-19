#ifndef TRIP_H
#define TRIP_H
#include <string>
#include "Storable.h"

class Trip : public Storable {
    int userId = 0;
    int vehicleId = 0;
    std::string startDate;   // YYYY-MM-DD
    std::string endDate;     // YYYY-MM-DD
    double fare = 0;
    std::string status = "Booked";   // Booked, Completed or Cancelled
public:
    Trip() {}
    Trip(int id, int userId, int vehicleId, const std::string& startDate,
         const std::string& endDate, double fare, const std::string& status = "Booked");

    std::string toString() const override;
    void fromString(const std::string& line) override;

    int getUserId() const { return userId; }
    int getVehicleId() const { return vehicleId; }
    const std::string& getStartDate() const { return startDate; }
    const std::string& getEndDate() const { return endDate; }
    double getFare() const { return fare; }
    const std::string& getStatus() const { return status; }
    int days() const;

    bool overlaps(const Trip& other) const;
    bool isUpcoming(const std::string& today) const;
    bool isPast(const std::string& today) const;

    void setStatus(const std::string& s) { status = s; }
    static double calculateFare(double dailyRate, const std::string& start, const std::string& end);
};

#endif
