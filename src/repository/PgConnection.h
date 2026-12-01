#pragma once

#include <cstddef>
#include <libpq-fe.h>
#include <string>
#include <vector>

namespace repository {

class PgResult {
public:
    explicit PgResult(PGresult* res) noexcept;
    ~PgResult();

    PgResult(const PgResult&) = delete;
    PgResult& operator=(const PgResult&) = delete;

    PgResult(PgResult&& other) noexcept;
    PgResult& operator=(PgResult&& other) noexcept;

    int rowCount() const noexcept;
    int affectedRows() const;
    std::string getString(int row, int col) const;
    int getInt(int row, int col) const;
    double getDouble(int row, int col) const;
    std::size_t getSizeT(int row, int col) const;

private:
    PGresult* res_ = nullptr;
};

class PgConnection {
public:
    explicit PgConnection(const std::string& conninfo);
    ~PgConnection();

    PgConnection(const PgConnection&) = delete;
    PgConnection& operator=(const PgConnection&) = delete;

    PgConnection(PgConnection&& other) noexcept;
    PgConnection& operator=(PgConnection&& other) noexcept;

    PgResult executeParams(const std::string& sql, const std::vector<std::string>& params = {});

private:
    PGconn* conn_ = nullptr;
};

} // namespace repository
