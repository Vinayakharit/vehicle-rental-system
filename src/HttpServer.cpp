#ifdef _WIN32
#  ifndef _WIN32_WINNT
#    define _WIN32_WINNT 0x0A00   // cpp-httplib needs Windows 10 APIs
#  endif
#endif
#include "httplib.h"
#include "HttpServer.h"
#include "Json.h"
#include "Date.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <functional>

using httplib::Request;
using httplib::Response;

HttpServer::HttpServer(Database& d, const std::string& w, int p) : db(d), webDir(w), port(p) {}

std::string HttpServer::newToken() {
    static std::random_device rd;
    static std::mt19937_64 gen(rd());
    std::ostringstream o;
    for (int i = 0; i < 2; ++i) o << std::hex << std::setw(16) << std::setfill('0') << gen();
    return o.str();
}

// Route helpers: every handler runs under the database mutex and turns Error objects into JSON.
struct Routes {
    HttpServer& s;

    void send(Response& res, int status, const json& body) {
        res.status = status;
        res.set_content(body.dump(), "application/json");
    }

    std::function<void(const Request&, Response&)> wrap(std::function<void(const Request&, Response&)> fn) {
        return [this, fn](const Request& req, Response& res) {
            std::lock_guard<std::mutex> lock(s.dbMutex);
            try {
                fn(req, res);
            } catch (const Error& e) {
                send(res, e.getCode(), errorJson(e));
            } catch (const json::exception&) {
                send(res, 400, errorJson(Error("Request body is not valid JSON", 400)));
            } catch (const std::exception& e) {
                std::cerr << "[error] " << e.what() << "\n";
                send(res, 500, errorJson(Error("Internal server error", 500)));
            }
        };
    }

    json body(const Request& req) {
        if (req.body.empty()) throw Error("Request body is required", 400);
        json j = json::parse(req.body);
        if (!j.is_object()) throw Error("Request body must be a JSON object", 400);
        return j;
    }

    const User& requireLogin(const Request& req) {
        std::string token = req.get_header_value("X-Token");
        auto it = s.sessions.find(token);
        if (token.empty() || it == s.sessions.end()) throw Error("Please log in first", 401);
        long i = s.db.users().indexOf(it->second);
        if (i < 0) { s.sessions.erase(it); throw Error("Please log in first", 401); }
        return s.db.users()[i];
    }
    const User& requireAdmin(const Request& req) {
        const User& u = requireLogin(req);
        if (!u.isAdmin()) throw Error("Only an administrator can do this", 403);
        return u;
    }
    int pathId(const Request& req) {
        try { return std::stoi(req.matches[1]); } catch (...) { throw Error("Invalid id", 400); }
    }
    Vehicle vehicleFrom(const json& j) {
        bool avail = true;
        if (j.contains("available")) {
            if (!j["available"].is_boolean()) throw Error("Field 'available' must be true or false", 400);
            avail = j["available"].get<bool>();
        }
        return Vehicle(0, getString(j, "type"), getString(j, "model"), getString(j, "regNo"),
                       getInt(j, "seats"), getNumber(j, "dailyRate"), avail);
    }

    void install(httplib::Server& svr) {
        Database& db = s.db;

        // ---------- Authentication ----------
        svr.Post("/api/register", wrap([&](const Request& req, Response& res) {
            json j = body(req);
            const User& u = db.registerUser(getString(j, "name"), getString(j, "phone", false),
                                            getString(j, "email", false), getString(j, "password"));
            send(res, 201, toJson(u));
        }));

        svr.Post("/api/login", wrap([&](const Request& req, Response& res) {
            json j = body(req);
            const User& u = db.login(getString(j, "username"), getString(j, "password"));
            std::string token = s.newToken();
            s.sessions[token] = u.getId();
            send(res, 200, { {"token", token}, {"role", u.getRole()}, {"name", u.getName()}, {"id", u.getId()} });
        }));

        svr.Post("/api/logout", wrap([&](const Request& req, Response& res) {
            s.sessions.erase(req.get_header_value("X-Token"));
            send(res, 200, { {"loggedOut", true} });
        }));

        // ---------- Vehicles ----------
        svr.Get("/api/vehicles", wrap([&](const Request& req, Response& res) {
            requireLogin(req);
            std::string type = req.get_param_value("type");
            std::string avail = req.get_param_value("available");
            std::string from = req.get_param_value("from"), to = req.get_param_value("to");
            if (!avail.empty() && avail != "true" && avail != "false")
                throw Error("Parameter 'available' must be true or false", 400);
            bool dates = !from.empty() || !to.empty();
            if (dates) {
                if (to.empty()) to = from;
                if (!DateUtil::isValid(from) || !DateUtil::isValid(to)) throw Error("Dates must be in YYYY-MM-DD format", 400);
                if (to < from) throw Error("End date cannot be before start date", 400);
            }
            json out = json::array();
            for (size_t i = 0; i < db.vehicles().size(); ++i) {
                const Vehicle& v = db.vehicles()[i];
                if (!type.empty() && type != "All" && v.getType() != type) continue;
                bool free = v.isAvailable() && (!dates || db.isAvailable(v.getId(), from, to));
                if (avail == "true" && !free) continue;
                if (avail == "false" && free) continue;
                json jv = toJson(v);
                if (dates) jv["freeForDates"] = free;
                out.push_back(jv);
            }
            send(res, 200, out);
        }));

        svr.Post("/api/vehicles", wrap([&](const Request& req, Response& res) {
            requireAdmin(req);
            send(res, 201, toJson(db.addVehicle(vehicleFrom(body(req)))));
        }));

        svr.Put(R"(/api/vehicles/(\d+))", wrap([&](const Request& req, Response& res) {
            requireAdmin(req);
            int id = pathId(req);
            send(res, 200, toJson(db.updateVehicle(id, vehicleFrom(body(req)))));
        }));

        svr.Delete(R"(/api/vehicles/(\d+))", wrap([&](const Request& req, Response& res) {
            requireAdmin(req);
            int id = pathId(req);
            db.removeVehicle(id);
            send(res, 200, { {"deleted", id} });
        }));

        // ---------- Users ----------
        svr.Get("/api/users", wrap([&](const Request& req, Response& res) {
            requireAdmin(req);
            json out = json::array();
            for (size_t i = 0; i < db.users().size(); ++i) out.push_back(toJson(db.users()[i]));
            send(res, 200, out);
        }));

        svr.Put(R"(/api/users/(\d+))", wrap([&](const Request& req, Response& res) {
            const User& admin = requireAdmin(req);
            int id = pathId(req);
            json j = body(req);
            std::string role = j.contains("role") ? getString(j, "role") : db.findUser(id).getRole();
            if (id == admin.getId() && role != "admin")
                throw Error("You cannot remove your own administrator role", 409);
            const User& u = db.updateUser(id, getString(j, "name"), getString(j, "phone", false),
                                          getString(j, "email", false), role);
            send(res, 200, toJson(u));
        }));

        // ---------- Trips ----------
        svr.Post("/api/trips", wrap([&](const Request& req, Response& res) {
            const User& u = requireLogin(req);
            json j = body(req);
            Trip t = db.bookTrip(Trip(0, u.getId(), getInt(j, "vehicleId"),
                                      getString(j, "startDate"), getString(j, "endDate"), 0));
            send(res, 201, toJson(t));
        }));

        svr.Get("/api/trips", wrap([&](const Request& req, Response& res) {
            const User& u = requireLogin(req);
            db.refreshStatuses();
            std::string status = req.get_param_value("status");
            if (!status.empty() && status != "upcoming" && status != "past" && status != "all")
                throw Error("Parameter 'status' must be upcoming or past", 400);
            std::string today = DateUtil::today();
            json out = json::array();
            for (size_t i = 0; i < db.trips().size(); ++i) {
                const Trip& t = db.trips()[i];
                if (!u.isAdmin() && t.getUserId() != u.getId()) continue;          // BR8
                if (status == "upcoming" && !t.isUpcoming(today)) continue;
                if (status == "past" && !t.isPast(today)) continue;
                json jt = toJson(t);
                long vi = db.vehicles().indexOf(t.getVehicleId());
                jt["vehicle"] = vi >= 0 ? db.vehicles()[vi].getModel() + " (" + db.vehicles()[vi].getRegNo() + ")"
                                        : std::string("Removed vehicle");
                long ui = db.users().indexOf(t.getUserId());
                jt["customer"] = ui >= 0 ? db.users()[ui].getName() : std::string("Unknown");
                out.push_back(jt);
            }
            send(res, 200, out);
        }));

        svr.Post(R"(/api/trips/(\d+)/cancel)", wrap([&](const Request& req, Response& res) {
            const User& u = requireLogin(req);
            send(res, 200, toJson(db.cancelTrip(pathId(req), u)));
        }));

        // Unknown API routes return JSON, not the static file 404 page
        svr.set_error_handler([](const Request& req, Response& res) {
            if (req.path.rfind("/api/", 0) == 0 && res.status == 404 && res.body.empty()) {
                res.set_content(R"({"error":"Unknown API route"})", "application/json");
            }
        });
    }
};

void HttpServer::run() {
    httplib::Server svr;
    Routes r{*this};
    r.install(svr);

    if (!svr.set_mount_point("/", webDir))
        std::cerr << "[warn] web folder '" << webDir << "' not found; only the API will work\n";

    svr.set_logger([](const Request& req, const Response& res) {
        std::cout << "[" << DateUtil::today() << "] " << req.method << " " << req.path
                  << " -> " << res.status << std::endl;
    });

    std::cout << "\n  Vehicle Rental Management System\n"
              << "  Server running at  http://localhost:" << port << "\n"
              << "  Press Ctrl+C to stop.\n" << std::endl;
    if (!svr.listen("0.0.0.0", port))
        std::cerr << "[error] could not start the server on port " << port
                  << " (is another program using it?)\n";
}
