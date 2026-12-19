# Vehicle Rental Management System (RentRide)

BCA Major Project - Vinayak Harit (24BCAN0511), School of Computer Applications, JECRC University, Jaipur.

A full-stack application: the business logic is object-oriented C++ (Serializable, Storable,
Vehicle, User, Trip, Table<T>, Database, Error), exposed as a REST API by a C++ HTTP server
(cpp-httplib + nlohmann/json), with an HTML/CSS/JavaScript frontend served by the same program.

## Quick start (Windows)

1. Install a g++ compiler (MinGW-w64), if you don't have one:
   - Download WinLibs from https://winlibs.com (UCRT runtime, latest release, Win64, .zip).
   - Extract it to `C:\mingw64` and add `C:\mingw64\bin` to the PATH
     (Start > "Edit the system environment variables" > Environment Variables > Path > New).
   - Open a new Command Prompt and check: `g++ --version`
2. Double-click **build.bat** (or run the command below in this folder):
   ```
   g++ -std=c++17 -O2 -Iinclude -Ithird_party src/*.cpp main.cpp -o rental.exe -lws2_32
   ```
3. Double-click **run.bat**. It starts the server and opens http://localhost:8080.
   If Windows Firewall asks, click Allow.
4. Log in as the administrator: **admin / admin123**, or register a new customer account.

To stop the server, close the console window or press Ctrl+C. All data is saved in the `data` folder.

A prebuilt `rental.exe` is included in the `prebuilt` folder in case you cannot install g++.
Copy it next to `run.bat` (into this folder) and run `run.bat`.

## Default data

On the first run the program creates:
- the administrator account `admin` / `admin123` (email admin@example.com)
- three sample vehicles: Swift Dzire (Car), Royal Enfield Classic 350 (Bike), Tempo Traveller (Van)

To start again from a clean state, stop the server and delete the files inside `data`.

## Logging in

The user name can be the person's name, email or phone number.

## Project structure

```
main.cpp                 entry point, starts the server
include/                 class declarations
  Serializable.h Storable.h Vehicle.h User.h Trip.h Table.h Database.h Error.h
  HttpServer.h Json.h Date.h
src/                     class implementations
  Storable.cpp Vehicle.cpp User.cpp Trip.cpp Database.cpp Date.cpp Json.cpp HttpServer.cpp
third_party/             httplib.h (cpp-httplib v0.18.3), json.hpp (nlohmann/json v3.11.3)
data/                    vehicles.dat users.dat trips.dat (created automatically)
web/                     index.html dashboard.html vehicles.html trips.html users.html
  css/style.css
  js/api.js auth.js vehicles.js trips.js users.js
tests/test_main.cpp      unit tests (build_tests.bat)
```

## REST API

| Method | Route | Purpose | Access |
|---|---|---|---|
| POST | /api/register | Create a customer account | Public |
| POST | /api/login | Log in, returns a token | Public |
| POST | /api/logout | End the session | Logged in |
| GET | /api/vehicles?type=&available=&from=&to= | List / filter vehicles | Logged in |
| POST | /api/vehicles | Add a vehicle | Admin |
| PUT | /api/vehicles/{id} | Edit a vehicle | Admin |
| DELETE | /api/vehicles/{id} | Remove a vehicle | Admin |
| GET | /api/users | List users | Admin |
| PUT | /api/users/{id} | Edit a user | Admin |
| POST | /api/trips | Book a trip | Logged in |
| GET | /api/trips?status=upcoming\|past | List trips (customers see only their own) | Logged in |
| POST | /api/trips/{id}/cancel | Cancel a booking | Owner / Admin |

Send the token from /api/login in the `X-Token` header. Errors return `{"error": "..."}`
with status 400, 401, 403, 404 or 409.

## Testing the API with Postman

1. POST `http://localhost:8080/api/login` with body (raw, JSON):
   `{"username": "admin", "password": "admin123"}`
2. Copy the `token` from the response.
3. Add a header `X-Token: <token>` to the next requests, e.g. POST `/api/trips` with
   `{"vehicleId": 1, "startDate": "2026-12-20", "endDate": "2026-12-23"}`.

## Business rules implemented

- A vehicle cannot be booked twice for overlapping dates (cancelled trips do not block).
- End date cannot be before the start date; start date cannot be in the past.
- Fare = number of days (both ends included) x daily rate.
- Registration numbers are unique; vehicles not in service cannot be booked.
- A vehicle with upcoming bookings cannot be removed.
- Customers see and cancel only their own bookings; a trip cannot be cancelled once it has started.
- Only administrators can manage vehicles and users.
