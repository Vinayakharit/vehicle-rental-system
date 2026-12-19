#ifndef USER_H
#define USER_H
#include <string>
#include "Storable.h"

class User : public Storable {
    std::string name;
    std::string phone;
    std::string email;
    std::string role;          // admin or customer
    std::string passwordHash;  // "salt$sha256(salt+password)"
public:
    User() {}
    User(int id, const std::string& name, const std::string& phone, const std::string& email,
         const std::string& role, const std::string& password);

    std::string toString() const override;
    void fromString(const std::string& line) override;

    const std::string& getName() const { return name; }
    const std::string& getPhone() const { return phone; }
    const std::string& getEmail() const { return email; }
    const std::string& getRole() const { return role; }
    bool isAdmin() const { return role == "admin"; }

    bool verify(const std::string& password) const;
    void setDetails(const std::string& name, const std::string& phone,
                    const std::string& email, const std::string& role);
    void validate() const;

    static void validatePassword(const std::string& password);
    static std::string hashPassword(const std::string& password, const std::string& salt);
    static std::string sha256(const std::string& data);
};

#endif
