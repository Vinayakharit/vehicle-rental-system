#include "Trip.h"
#include "Date.h"
#include <sstream>
#include <iomanip>

Trip::Trip(int id_, int userId_, int vehicleId_, const std::string& start, const std::string& end,
           double fare_, const std::string& status_)
    : userId(userId_), vehicleId(vehicleId_), startDate(start), endDate(end), fare(fare_), status(status_) {
    id = id_;
}

bool Trip::overlaps(const Trip& other) const {
    if (vehicleId != other.vehicleId) return false;
    if (status == "Cancelled" || other.status == "Cancelled") return false;
    return startDate <= other.endDate && endDate >= other.startDate;
}

bool Trip::isUpcoming(const std::string& today) const { return status != "Cancelled" && startDate >= today; }
bool Trip::isPast(const std::string& today) const { return status != "Cancelled" && endDate < today; }
int Trip::days() const { return DateUtil::daysInclusive(startDate, endDate); }

double Trip::calculateFare(double dailyRate, const std::string& start, const std::string& end) {
    if (!DateUtil::isValid(start) || !DateUtil::isValid(end))
        throw Error("Dates must be valid and in YYYY-MM-DD format", 400);
    if (end < start) throw Error("End date cannot be before start date", 400);
    return DateUtil::daysInclusive(start, end) * dailyRate;
}

std::string Trip::toString() const {
    std::ostringstream o;
    o << id << '|' << userId << '|' << vehicleId << '|' << startDate << '|' << endDate << '|'
      << std::fixed << std::setprecision(2) << fare << '|' << status;
    return o.str();
}

void Trip::fromString(const std::string& line) {
    auto p = split(line);
    if (p.size() != 7 || !DateUtil::isValid(p[3]) || !DateUtil::isValid(p[4]))
        throw Error("Malformed trip record: " + line, 500);
    try {
        id = std::stoi(p[0]); userId = std::stoi(p[1]); vehicleId = std::stoi(p[2]);
        startDate = p[3]; endDate = p[4]; fare = std::stod(p[5]); status = p[6];
    } catch (const std::exception&) {
        throw Error("Malformed trip record: " + line, 500);
    }
}
