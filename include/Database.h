#ifndef DATABASE_H
#define DATABASE_H
#include <string>
#include <vector>
#include "Table.h"
#include "Vehicle.h"
#include "User.h"
#include "Trip.h"

// Abstraction over file I/O. Owns all tables; only const references leave this class.
class Database {
    std::string dir;
    Table<Vehicle> vehicleTable;
    Table<User>    userTable;
    Table<Trip>    tripTable;

    template <class T> void loadTable(Table<T>& table, const std::string& file);
    template <class T> void saveTable(const Table<T>& table, const std::string& file) const;
    void saveVehicles() const;
    void saveUsers() const;
    void saveTrips() const;
    void seed();   // first run: default administrator and sample vehicles
public:
    explicit Database(const std::string& dataDir = "data");
    void load();                       // read all files
    void saveAll() const;              // write all files

    const Table<Vehicle>& vehicles() const { return vehicleTable; }
    const Table<User>&    users() const    { return userTable; }
    const Table<Trip>&    trips() const    { return tripTable; }

    const Vehicle& findVehicle(int id) const;   // throws Error 404
    const User&    findUser(int id) const;
    const Trip&    findTrip(int id) const;

    // Users
    const User& registerUser(const std::string& name, const std::string& phone,
                             const std::string& email, const std::string& password);
    const User& login(const std::string& username, const std::string& password) const;
    const User& updateUser(int id, const std::string& name, const std::string& phone,
                           const std::string& email, const std::string& role);

    // Vehicles
    const Vehicle& addVehicle(const Vehicle& v);
    const Vehicle& updateVehicle(int id, const Vehicle& v);
    void removeVehicle(int id);
    bool isAvailable(int vehicleId, const std::string& start, const std::string& end,
                     int ignoreTripId = 0) const;

    // Trips
    Trip bookTrip(const Trip& t);      // throws Error on conflict
    const Trip& cancelTrip(int tripId, const User& by);
    void refreshStatuses();            // Booked -> Completed once the end date has passed
};

#endif
