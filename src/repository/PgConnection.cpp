#include "repository/PgConnection.h"
#include "repository/RepositoryError.h"

#include <utility>

namespace repository {

PgResult::PgResult(PGresult* res) noexcept
    : res_(res) {}

PgResult::~PgResult() {
    if (res_ != nullptr) {
        PQclear(res_);
    }
}

PgResult::PgResult(PgResult&& other) noexcept
    : res_(other.res_) {
    other.res_ = nullptr;
}

PgResult& PgResult::operator=(PgResult&& other) noexcept {
    if (this != &other) {
        if (res_ != nullptr) {
            PQclear(res_);
        }
        res_ = other.res_;
        other.res_ = nullptr;
    }
    return *this;
}

int PgResult::rowCount() const noexcept {
    return (res_ != nullptr) ? PQntuples(res_) : 0;
}

int PgResult::affectedRows() const {
    if (res_ == nullptr) {
        return 0;
    }
    const char* tuples = PQcmdTuples(res_);
    if (tuples == nullptr || tuples[0] == '\0') {
        return 0;
    }
    return std::stoi(tuples);
}

std::string PgResult::getString(int row, int col) const {
    const char* val = PQgetvalue(res_, row, col);
    return (val != nullptr) ? std::string(val) : std::string();
}

int PgResult::getInt(int row, int col) const {
    return std::stoi(getString(row, col));
}

double PgResult::getDouble(int row, int col) const {
    return std::stod(getString(row, col));
}

std::size_t PgResult::getSizeT(int row, int col) const {
    return static_cast<std::size_t>(std::stoull(getString(row, col)));
}

PgConnection::PgConnection(const std::string& conninfo)
    : conn_(PQconnectdb(conninfo.c_str())) {
    if (conn_ == nullptr) {
        throw RepositoryError("Failed to allocate PostgreSQL connection object.");
    }
    if (PQstatus(conn_) != CONNECTION_OK) {
        const std::string err = PQerrorMessage(conn_);
        PQfinish(conn_);
        conn_ = nullptr;
        throw RepositoryError("PostgreSQL connection error: " + err);
    }
}

PgConnection::~PgConnection() {
    if (conn_ != nullptr) {
        PQfinish(conn_);
    }
}

PgConnection::PgConnection(PgConnection&& other) noexcept
    : conn_(other.conn_) {
    other.conn_ = nullptr;
}

PgConnection& PgConnection::operator=(PgConnection&& other) noexcept {
    if (this != &other) {
        if (conn_ != nullptr) {
            PQfinish(conn_);
        }
        conn_ = other.conn_;
        other.conn_ = nullptr;
    }
    return *this;
}

PgResult PgConnection::executeParams(const std::string& sql, const std::vector<std::string>& params) {
    if (conn_ == nullptr || PQstatus(conn_) != CONNECTION_OK) {
        throw RepositoryError("Database connection is not active.");
    }

    std::vector<const char*> paramValues;
    paramValues.reserve(params.size());
    for (const auto& p : params) {
        paramValues.push_back(p.c_str());
    }

    PGresult* raw = PQexecParams(
        conn_,
        sql.c_str(),
        static_cast<int>(paramValues.size()),
        nullptr,
        paramValues.empty() ? nullptr : paramValues.data(),
        nullptr,
        nullptr,
        0
    );

    if (raw == nullptr) {
        throw RepositoryError("Query execution failed: out of memory or lost connection.");
    }

    PgResult result(raw);
    const ExecStatusType status = PQresultStatus(raw);
    if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK) {
        throw RepositoryError(std::string("SQL error: ") + PQresultErrorMessage(raw));
    }

    return result;
}

} // namespace repository
