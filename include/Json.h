#ifndef JSON_CONVERT_H
#define JSON_CONVERT_H
#include "json.hpp"
#include "Vehicle.h"
#include "User.h"
#include "Trip.h"
#include "Error.h"

using json = nlohmann::json;

// JSON conversion for the entities (file storage still uses toString()).
json toJson(const Vehicle& v);
json toJson(const User& u);          // never includes the password hash
json toJson(const Trip& t);
json errorJson(const Error& e);

// Read helpers that throw Error(400) when a field is missing or of the wrong type.
std::string getString(const json& j, const char* key, bool required = true);
int getInt(const json& j, const char* key);
double getNumber(const json& j, const char* key);

#endif
