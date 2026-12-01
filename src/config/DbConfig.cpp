#include "config/DbConfig.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

namespace config {

namespace {

std::string trim(const std::string& s) {
    const auto first = std::find_if_not(s.begin(), s.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
    if (first == s.end()) {
        return "";
    }
    const auto last = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) {
        return std::isspace(c) != 0;
    }).base();
    return std::string(first, last);
}

std::unordered_map<std::string, std::string> parseEnvFile(const std::string& path) {
    std::unordered_map<std::string, std::string> values;
    std::ifstream in(path);
    if (!in.is_open()) {
        return values;
    }

    std::string line;
    while (std::getline(in, line)) {
        std::string cleaned = trim(line);
        if (cleaned.empty() || cleaned[0] == '#') {
            continue;
        }
        const std::size_t eqPos = cleaned.find('=');
        if (eqPos == std::string::npos) {
            continue;
        }
        std::string key = trim(cleaned.substr(0, eqPos));
        std::string val = trim(cleaned.substr(eqPos + 1));
        if (val.size() >= 2 &&
            ((val.front() == '"' && val.back() == '"') ||
             (val.front() == '\'' && val.back() == '\''))) {
            val = val.substr(1, val.size() - 2);
        }
        if (!key.empty()) {
            values[key] = val;
        }
    }
    return values;
}

std::string getSetting(const char* envName,
                       const std::unordered_map<std::string, std::string>& fileValues,
                       const std::string& defaultValue = "") {
    if (const char* envVal = std::getenv(envName)) {
        if (envVal[0] != '\0') {
            return std::string(envVal);
        }
    }
    const auto it = fileValues.find(envName);
    if (it != fileValues.end() && !it->second.empty()) {
        return it->second;
    }
    return defaultValue;
}

std::string escapeConnValue(const std::string& value) {
    std::string escaped = "'";
    for (char c : value) {
        if (c == '\'' || c == '\\') {
            escaped.push_back('\\');
        }
        escaped.push_back(c);
    }
    escaped.push_back('\'');
    return escaped;
}

} // namespace

DbConfig DbConfig::load(const std::string& envFilePath) {
    const auto fileValues = parseEnvFile(envFilePath);

    DbConfig cfg;
    cfg.host = getSetting("DB_HOST", fileValues, "localhost");
    cfg.port = getSetting("DB_PORT", fileValues, "5432");
    cfg.dbname = getSetting("DB_NAME", fileValues);
    cfg.user = getSetting("DB_USER", fileValues);
    cfg.password = getSetting("DB_PASSWORD", fileValues);

    if (cfg.dbname.empty() || cfg.user.empty()) {
        throw std::runtime_error(
            "Database configuration is incomplete. Set DB_NAME and DB_USER via environment variables or .env file."
        );
    }

    return cfg;
}

std::string DbConfig::toConnectionString() const {
    return "host=" + escapeConnValue(host) +
           " port=" + escapeConnValue(port) +
           " dbname=" + escapeConnValue(dbname) +
           " user=" + escapeConnValue(user) +
           " password=" + escapeConnValue(password);
}

} // namespace config
