#include "Database.h"
#include "Date.h"
#include <fstream>
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;

static std::string lower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

Database::Database(const std::string& dataDir) : dir(dataDir) {}

template <class T>
void Database::loadTable(Table<T>& table, const std::string& file) {
    table.records.clear();
    std::string path = dir + "/" + file;
    std::ifstream in(path);
    if (!in) {                                   // missing file: start empty and create it
        std::cout << "[data] " << path << " not found, creating an empty file\n";
        std::ofstream create(path);
        if (!create) throw Error("Cannot create data file " + path, 500);
        return;
    }
    std::string line; int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (line.empty() || line == "\r") continue;
        try {
            T rec; rec.fromString(line);
            if (table.indexOf(rec.getId()) != -1) throw Error("Duplicate id in " + file, 500);
            table.add(rec);
        } catch (const Error& e) {               // report and skip; the server keeps running
            std::cerr << "[data] " << file << " line " << lineNo << " skipped: " << e.what() << "\n";
        }
    }
}

template <class T>
void Database::saveTable(const Table<T>& table, const std::string& file) const {
    std::string path = dir + "/" + file, tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) throw Error("Cannot write data file " + path, 500);
        for (size_t i = 0; i < table.size(); ++i) table[i].save(out);   // polymorphic toString()
    }
    std::error_code ec;
    fs::rename(tmp, path, ec);                   // replace in one step so a crash cannot half-write
    if (ec) { fs::remove(path, ec); fs::rename(tmp, path, ec); }
    if (ec) throw Error("Cannot save data file " + path, 500);
}

void Database::saveVehicles() const { saveTable(vehicleTable, "vehicles.dat"); }
void Database::saveUsers() const    { saveTable(userTable, "users.dat"); }
void Database::saveTrips() const    { saveTable(tripTable, "trips.dat"); }
void Database::saveAll() const      { saveVehicles(); saveUsers(); saveTrips(); }

void Database::load() {
    std::error_code ec;
    fs::create_directories(dir, ec);
    loadTable(vehicleTable, "vehicles.dat");
    loadTable(userTable, "users.dat");
    loadTable(tripTable, "trips.dat");
    seed();
    refreshStatuses();
    std::cout << "[data] loaded " << vehicleTable.size() << " vehicles, " << userTable.size()
              << " users, " << tripTable.size() << " trips" << std::endl;
}

void Database::seed() {
    if (userTable.size() == 0) {
        userTable.add(User(1, "admin", "", "admin@example.com", "admin", "admin123"));
        saveUsers();
        std::cout << "[data] created default administrator  (login: admin / admin123)\n";
    }
    if (vehicleTable.size() == 0) {
        vehicleTable.add(Vehicle(1, "Car", "Swift Dzire", "RJ14AB1234", 5, 1800));
        vehicleTable.add(Vehicle(2, "Bike", "Royal Enfield Classic 350", "RJ14CD5678", 2, 900));
        vehicleTable.add(Vehicle(3, "Van", "Tempo Traveller", "RJ14EF9012", 12, 3500));
        saveVehicles();
        std::cout << "[data] added 3 sample vehicles\n";
    }
}

const Vehicle& Database::findVehicle(int id) const {
    long i = vehicleTable.indexOf(id);
    if (i < 0) throw Error("Vehicle not found", 404);
    return vehicleTable[i];
}
const User& Database::findUser(int id) const {
    long i = userTable.indexOf(id);
    if (i < 0) throw Error("User not found", 404);
    return userTable[i];
}
const Trip& Database::findTrip(int id) const {
    long i = tripTable.indexOf(id);
    if (i < 0) throw Error("Trip not found", 404);
    return tripTable[i];
}

// ---------------- Users ----------------
const User& Database::registerUser(const std::string& name, const std::string& phone,
                                   const std::string& email, const std::string& password) {
    User u(userTable.nextId(), name, phone, email, "customer", password);   // validates
    for (size_t i = 0; i < userTable.size(); ++i) {
        if (lower(userTable[i].getName()) == lower(u.getName())) throw Error("This name is already registered", 409);
        if (!u.getEmail().empty() && lower(userTable[i].getEmail()) == lower(u.getEmail()))
            throw Error("This email is already registered", 409);
        if (!u.getPhone().empty() && userTable[i].getPhone() == u.getPhone())
            throw Error("This phone number is already registered", 409);
    }
    userTable.add(u);
    saveUsers();
    return userTable[userTable.size() - 1];
}

// The user name can be the name, the email or the phone number.
const User& Database::login(const std::string& username, const std::string& password) const {
    std::string key = lower(username);
    for (size_t i = 0; i < userTable.size(); ++i) {
        const User& u = userTable[i];
        if (lower(u.getName()) == key || (!u.getEmail().empty() && lower(u.getEmail()) == key) ||
            (!u.getPhone().empty() && u.getPhone() == key)) {
            if (u.verify(password)) return u;
            break;
        }
    }
    throw Error("Invalid user name or password", 401);
}

const User& Database::updateUser(int id, const std::string& name, const std::string& phone,
                                 const std::string& email, const std::string& role) {
    long i = userTable.indexOf(id);
    if (i < 0) throw Error("User not found", 404);
    User u = userTable[i];
    u.setDetails(name, phone, email, role);   // validates
    for (size_t k = 0; k < userTable.size(); ++k) {
        if ((long)k == i) continue;
        if (lower(userTable[k].getName()) == lower(u.getName())) throw Error("This name is already registered", 409);
        if (!u.getEmail().empty() && lower(userTable[k].getEmail()) == lower(u.getEmail()))
            throw Error("This email is already registered", 409);
    }
    if (userTable[i].isAdmin() && !u.isAdmin()) {
        int admins = 0;
        for (size_t k = 0; k < userTable.size(); ++k) if (userTable[k].isAdmin()) ++admins;
        if (admins <= 1) throw Error("At least one administrator must remain", 409);
    }
    userTable.update(i, u);
    saveUsers();
    return userTable[i];
}

// ---------------- Vehicles ----------------
const Vehicle& Database::addVehicle(const Vehicle& in) {
    Vehicle v(vehicleTable.nextId(), in.getType(), in.getModel(), in.getRegNo(), in.getSeats(),
              in.getDailyRate(), in.isAvailable());
    v.validate();
    for (size_t i = 0; i < vehicleTable.size(); ++i)
        if (vehicleTable[i].getRegNo() == v.getRegNo())
            throw Error("A vehicle with this registration number already exists", 409);   // BR5
    vehicleTable.add(v);
    saveVehicles();
    return vehicleTable[vehicleTable.size() - 1];
}

const Vehicle& Database::updateVehicle(int id, const Vehicle& in) {
    long i = vehicleTable.indexOf(id);
    if (i < 0) throw Error("Vehicle not found", 404);
    Vehicle v(id, in.getType(), in.getModel(), in.getRegNo(), in.getSeats(), in.getDailyRate(), in.isAvailable());
    v.validate();
    for (size_t k = 0; k < vehicleTable.size(); ++k)
        if ((long)k != i && vehicleTable[k].getRegNo() == v.getRegNo())
            throw Error("A vehicle with this registration number already exists", 409);
    vehicleTable.update(i, v);
    saveVehicles();
    return vehicleTable[i];
}

void Database::removeVehicle(int id) {
    long i = vehicleTable.indexOf(id);
    if (i < 0) throw Error("Vehicle not found", 404);
    std::string today = DateUtil::today();
    for (size_t k = 0; k < tripTable.size(); ++k) {
        const Trip& t = tripTable[k];
        if (t.getVehicleId() == id && t.getStatus() == "Booked" && t.getEndDate() >= today)
            throw Error("This vehicle has upcoming bookings and cannot be removed", 409);   // BR7
    }
    vehicleTable.remove(i);
    saveVehicles();
}

bool Database::isAvailable(int vehicleId, const std::string& start, const std::string& end, int ignoreTripId) const {
    Trip probe(0, 0, vehicleId, start, end, 0);
    for (size_t k = 0; k < tripTable.size(); ++k) {
        const Trip& t = tripTable[k];
        if (t.getId() != ignoreTripId && probe.overlaps(t)) return false;            // BR1, BR9
    }
    return true;
}

// ---------------- Trips ----------------
Trip Database::bookTrip(const Trip& req) {
    findUser(req.getUserId());
    const Vehicle& v = findVehicle(req.getVehicleId());                               // 404
    double fare = Trip::calculateFare(v.getDailyRate(), req.getStartDate(), req.getEndDate());   // BR2, BR4
    if (req.getStartDate() < DateUtil::today())
        throw Error("Start date cannot be in the past", 400);                         // BR3
    if (!v.isAvailable()) throw Error("This vehicle is not in service", 409);         // BR6
    if (!isAvailable(v.getId(), req.getStartDate(), req.getEndDate()))
        throw Error("Vehicle is already booked for the selected dates", 409);         // BR1
    Trip t(tripTable.nextId(), req.getUserId(), v.getId(), req.getStartDate(), req.getEndDate(), fare, "Booked");
    tripTable.add(t);
    saveTrips();
    return t;
}

const Trip& Database::cancelTrip(int tripId, const User& by) {
    long i = tripTable.indexOf(tripId);
    if (i < 0) throw Error("Trip not found", 404);
    Trip t = tripTable[i];
    if (!by.isAdmin() && t.getUserId() != by.getId())
        throw Error("You can cancel only your own bookings", 403);                    // BR8
    if (t.getStatus() == "Cancelled") throw Error("This booking is already cancelled", 409);
    if (t.getStartDate() <= DateUtil::today()) throw Error("This trip has already started", 409);
    t.setStatus("Cancelled");
    tripTable.update(i, t);
    saveTrips();
    return tripTable[i];
}

void Database::refreshStatuses() {
    std::string today = DateUtil::today();
    bool changed = false;
    for (size_t i = 0; i < tripTable.size(); ++i) {
        if (tripTable[i].getStatus() == "Booked" && tripTable[i].getEndDate() < today) {
            Trip t = tripTable[i]; t.setStatus("Completed"); tripTable.update(i, t); changed = true;
        }
    }
    if (changed) saveTrips();
}
