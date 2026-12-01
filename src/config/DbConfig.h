#pragma once

#include <string>

namespace config {

struct DbConfig {
    std::string host;
    std::string port;
    std::string dbname;
    std::string user;
    std::string password;

    static DbConfig load(const std::string& envFilePath = ".env");
    std::string toConnectionString() const;
};

} // namespace config
