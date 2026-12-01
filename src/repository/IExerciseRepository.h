#pragma once

#include <optional>
#include <vector>

#include "domain/Exercise.h"

namespace repository {

class IExerciseRepository {
public:
    virtual ~IExerciseRepository() = default;

    virtual domain::Exercise create(const domain::Exercise& exercise) = 0;
    virtual std::optional<domain::Exercise> findById(int id) = 0;
    virtual std::vector<domain::Exercise> findAll() = 0;
    virtual bool update(const domain::Exercise& exercise) = 0;
    virtual bool remove(int id) = 0;
};

} // namespace repository
