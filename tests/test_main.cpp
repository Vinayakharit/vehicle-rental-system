// Unit tests for the core classes (report Section 7.7).
// Build: g++ -std=c++17 -Iinclude tests/test_main.cpp src/Trip.cpp src/Vehicle.cpp src/User.cpp src/Storable.cpp src/Date.cpp -o run_tests
#include <cassert>
#include <iostream>
#include <sstream>
#include "Trip.h"
#include "Vehicle.h"
#include "User.h"
#include "Table.h"

void testOverlap() {
    Trip a(1, 1, 3, "2026-12-10", "2026-12-12", 5400);
    Trip b(2, 2, 3, "2026-12-12", "2026-12-14", 5400);  // shares one day
    Trip c(3, 2, 3, "2026-12-13", "2026-12-14", 3600);  // starts after a
    assert(a.overlaps(b) == true);
    assert(a.overlaps(c) == false);
    Trip d(4, 2, 3, "2026-12-10", "2026-12-12", 5400, "Cancelled");
    assert(a.overlaps(d) == false);                       // cancelled trips do not block
    Trip e(5, 2, 4, "2026-12-10", "2026-12-12", 5400);
    assert(a.overlaps(e) == false);                       // different vehicle
    std::cout << "testOverlap passed\n";
}

void testFare() {
    assert(Trip::calculateFare(1800, "2026-12-20", "2026-12-23") == 7200);   // 4 days
    assert(Trip::calculateFare(900, "2026-12-20", "2026-12-20") == 900);     // single day
    bool thrown = false;
    try { Trip::calculateFare(900, "2026-12-21", "2026-12-20"); } catch (const Error& e) { thrown = e.getCode() == 400; }
    assert(thrown);
    std::cout << "testFare passed\n";
}

void testVehicleValidation() {
    bool thrown = false;
    try { Vehicle(1, "Car", "Test", "RJ01", 5, -500).validate(); } catch (const Error&) { thrown = true; }
    assert(thrown);
    Vehicle ok(1, "Car", "Swift", "rj 14 ab 1234", 5, 1800);
    ok.validate();
    assert(ok.getRegNo() == "RJ14AB1234");
    std::cout << "testVehicleValidation passed\n";
}

void testSerialization() {
    Vehicle v(7, "Van", "Tempo Traveller", "RJ14EF9012", 12, 3500);
    const Serializable& s = v;                            // polymorphic call through base reference
    Vehicle back; back.fromString(s.toString());
    assert(back.getId() == 7 && back.getModel() == "Tempo Traveller" && back.getSeats() == 12);
    User u(2, "Asha", "9876543210", "asha@example.com", "customer", "secret1");
    assert(u.toString().find("secret1") == std::string::npos);   // only the hash is stored
    assert(u.verify("secret1") && !u.verify("wrong"));
    std::cout << "testSerialization passed\n";
}

void testTable() {
    Table<Vehicle> t;
    t.add(Vehicle(1, "Car", "A", "R1", 5, 100));
    t.add(Vehicle(2, "Bike", "B", "R2", 2, 50));
    assert(t.size() == 2 && t[1].getModel() == "B" && t.indexOf(2) == 1 && t.nextId() == 3);
    std::cout << "testTable passed\n";
}

int main() {
    testOverlap(); testFare(); testVehicleValidation(); testSerialization(); testTable();
    std::cout << "All unit tests passed.\n";
}
