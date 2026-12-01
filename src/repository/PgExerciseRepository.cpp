#include "repository/PgExerciseRepository.h"

namespace repository {

PgExerciseRepository::PgExerciseRepository(PgConnection& connection)
    : conn_(connection) {}

domain::Exercise PgExerciseRepository::create(const domain::Exercise& exercise) {
    PgResult res = conn_.executeParams(
        "INSERT INTO exercises (name, muscle_group) "
        "VALUES ($1, $2) "
        "RETURNING id, name, muscle_group;",
        {exercise.name(), exercise.muscleGroup()}
    );

    return domain::Exercise(
        res.getInt(0, 0),
        res.getString(0, 1),
        res.getString(0, 2)
    );
}

std::optional<domain::Exercise> PgExerciseRepository::findById(int id) {
    PgResult res = conn_.executeParams(
        "SELECT id, name, muscle_group FROM exercises WHERE id = $1;",
        {std::to_string(id)}
    );

    if (res.rowCount() == 0) {
        return std::nullopt;
    }

    return domain::Exercise(
        res.getInt(0, 0),
        res.getString(0, 1),
        res.getString(0, 2)
    );
}

std::vector<domain::Exercise> PgExerciseRepository::findAll() {
    PgResult res = conn_.executeParams(
        "SELECT id, name, muscle_group FROM exercises ORDER BY id ASC;"
    );

    std::vector<domain::Exercise> items;
    const int count = res.rowCount();
    items.reserve(static_cast<std::size_t>(count));

    for (int i = 0; i < count; ++i) {
        items.emplace_back(
            res.getInt(i, 0),
            res.getString(i, 1),
            res.getString(i, 2)
        );
    }

    return items;
}

bool PgExerciseRepository::update(const domain::Exercise& exercise) {
    PgResult res = conn_.executeParams(
        "UPDATE exercises SET name = $1, muscle_group = $2 WHERE id = $3;",
        {exercise.name(), exercise.muscleGroup(), std::to_string(exercise.id())}
    );
    return res.affectedRows() > 0;
}

bool PgExerciseRepository::remove(int id) {
    PgResult res = conn_.executeParams(
        "DELETE FROM exercises WHERE id = $1;",
        {std::to_string(id)}
    );
    return res.affectedRows() > 0;
}

} // namespace repository
