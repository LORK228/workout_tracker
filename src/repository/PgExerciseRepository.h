#pragma once

#include "repository/IExerciseRepository.h"
#include "repository/PgConnection.h"

namespace repository {

class PgExerciseRepository : public IExerciseRepository {
public:
    explicit PgExerciseRepository(PgConnection& connection);

    domain::Exercise create(const domain::Exercise& exercise) override;
    std::optional<domain::Exercise> findById(int id) override;
    std::vector<domain::Exercise> findAll() override;
    bool update(const domain::Exercise& exercise) override;
    bool remove(int id) override;

private:
    PgConnection& conn_;
};

} // namespace repository
