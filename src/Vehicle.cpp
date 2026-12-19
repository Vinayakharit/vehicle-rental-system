#include "Vehicle.h"
#include <sstream>
#include <iomanip>

Vehicle::Vehicle(int id_, const std::string& type_, const std::string& model_, const std::string& regNo_,
                 int seats_, double dailyRate_, bool available_)
    : type(clean(type_)), model(clean(model_)), regNo(clean(regNo_)),
      seats(seats_), dailyRate(dailyRate_), available(available_) {
    id = id_;
    for (char& c : regNo) c = (char)std::toupper((unsigned char)c);
    std::string r; for (char c : regNo) if (c != ' ') r += c;   // "RJ 14 AB 1234" -> "RJ14AB1234"
    regNo = r;
}

void Vehicle::validate() const {
    if (type != "Car" && type != "Bike" && type != "Van")
        throw Error("Vehicle type must be Car, Bike or Van", 400);
    if (model.empty() || model.size() > 60) throw Error("Model is required (up to 60 characters)", 400);
    if (regNo.empty() || regNo.size() > 20) throw Error("Registration number is required", 400);
    if (seats < 1 || seats > 50) throw Error("Seats must be a whole number between 1 and 50", 400);
    if (!(dailyRate > 0)) throw Error("Daily rate must be greater than zero", 400);
}

std::string Vehicle::toString() const {
    std::ostringstream o;
    o << id << '|' << type << '|' << model << '|' << regNo << '|' << seats << '|'
      << std::fixed << std::setprecision(2) << dailyRate << '|' << (available ? 1 : 0);
    return o.str();
}

void Vehicle::fromString(const std::string& line) {
    auto p = split(line);
    if (p.size() != 7) throw Error("Malformed vehicle record: " + line, 500);
    try {
        id = std::stoi(p[0]); type = p[1]; model = p[2]; regNo = p[3];
        seats = std::stoi(p[4]); dailyRate = std::stod(p[5]); available = p[6] == "1";
    } catch (const std::exception&) {
        throw Error("Malformed vehicle record: " + line, 500);
    }
}
