#include "Json.h"

json toJson(const Vehicle& v) {
    return { {"id", v.getId()}, {"type", v.getType()}, {"model", v.getModel()}, {"regNo", v.getRegNo()},
             {"seats", v.getSeats()}, {"dailyRate", v.getDailyRate()}, {"available", v.isAvailable()} };
}
json toJson(const User& u) {
    return { {"id", u.getId()}, {"name", u.getName()}, {"phone", u.getPhone()},
             {"email", u.getEmail()}, {"role", u.getRole()} };
}
json toJson(const Trip& t) {
    return { {"tripId", t.getId()}, {"userId", t.getUserId()}, {"vehicleId", t.getVehicleId()},
             {"startDate", t.getStartDate()}, {"endDate", t.getEndDate()}, {"days", t.days()},
             {"fare", t.getFare()}, {"status", t.getStatus()} };
}
json errorJson(const Error& e) { return { {"error", e.what()} }; }

std::string getString(const json& j, const char* key, bool required) {
    if (!j.contains(key) || j[key].is_null()) {
        if (required) throw Error(std::string("Field '") + key + "' is required", 400);
        return "";
    }
    if (!j[key].is_string()) throw Error(std::string("Field '") + key + "' must be text", 400);
    std::string s = j[key].get<std::string>();
    if (required && s.find_first_not_of(" \t") == std::string::npos)
        throw Error(std::string("Field '") + key + "' is required", 400);
    return s;
}
int getInt(const json& j, const char* key) {
    if (!j.contains(key) || j[key].is_null() || (j[key].is_string() && j[key].get<std::string>().empty())) throw Error(std::string("Field '") + key + "' is required", 400);
    const json& v = j[key];
    if (v.is_number_integer()) return v.get<int>();
    if (v.is_number_float() && v.get<double>() == (int)v.get<double>()) return (int)v.get<double>();
    if (v.is_string()) { try { size_t p; int n = std::stoi(v.get<std::string>(), &p);
        if (p == v.get<std::string>().size()) return n; } catch (...) {} }
    throw Error(std::string("Field '") + key + "' must be a whole number", 400);
}
double getNumber(const json& j, const char* key) {
    if (!j.contains(key) || j[key].is_null() || (j[key].is_string() && j[key].get<std::string>().empty())) throw Error(std::string("Field '") + key + "' is required", 400);
    const json& v = j[key];
    if (v.is_number()) return v.get<double>();
    if (v.is_string()) { try { size_t p; double n = std::stod(v.get<std::string>(), &p);
        if (p == v.get<std::string>().size()) return n; } catch (...) {} }
    throw Error(std::string("Field '") + key + "' must be a number", 400);
}
