#include "repository/PgWorkoutRepository.h"

#include <iomanip>
#include <locale>
#include <sstream>

namespace repository {

namespace {

std::string formatDouble(double value) {
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(2) << value;
    return oss.str();
}

} // namespace

PgWorkoutRepository::PgWorkoutRepository(PgConnection& connection)
    : conn_(connection) {}

domain::WorkoutSession PgWorkoutRepository::createSession(const domain::WorkoutSession& session) {
    PgResult res = conn_.executeParams(
        "INSERT INTO workout_sessions (session_date, duration_minutes, notes) "
        "VALUES ($1, $2, $3) "
        "RETURNING id, session_date::text, duration_minutes, notes;",
        {session.date(), std::to_string(session.durationMinutes()), session.notes()}
    );

    return domain::WorkoutSession(
        res.getInt(0, 0),
        res.getString(0, 1),
        res.getInt(0, 2),
        res.getString(0, 3)
    );
}

std::optional<domain::WorkoutSession> PgWorkoutRepository::findSessionById(int id) {
    PgResult res = conn_.executeParams(
        "SELECT id, session_date::text, duration_minutes, notes "
        "FROM workout_sessions WHERE id = $1;",
        {std::to_string(id)}
    );

    if (res.rowCount() == 0) {
        return std::nullopt;
    }

    return domain::WorkoutSession(
        res.getInt(0, 0),
        res.getString(0, 1),
        res.getInt(0, 2),
        res.getString(0, 3)
    );
}

std::vector<domain::WorkoutSession> PgWorkoutRepository::findAllSessions() {
    PgResult res = conn_.executeParams(
        "SELECT id, session_date::text, duration_minutes, notes "
        "FROM workout_sessions ORDER BY session_date DESC, id DESC;"
    );

    std::vector<domain::WorkoutSession> sessions;
    const int count = res.rowCount();
    sessions.reserve(static_cast<std::size_t>(count));

    for (int i = 0; i < count; ++i) {
        sessions.emplace_back(
            res.getInt(i, 0),
            res.getString(i, 1),
            res.getInt(i, 2),
            res.getString(i, 3)
        );
    }

    return sessions;
}

bool PgWorkoutRepository::updateSession(const domain::WorkoutSession& session) {
    PgResult res = conn_.executeParams(
        "UPDATE workout_sessions "
        "SET session_date = $1, duration_minutes = $2, notes = $3 "
        "WHERE id = $4;",
        {
            session.date(),
            std::to_string(session.durationMinutes()),
            session.notes(),
            std::to_string(session.id())
        }
    );
    return res.affectedRows() > 0;
}

bool PgWorkoutRepository::removeSession(int id) {
    PgResult res = conn_.executeParams(
        "DELETE FROM workout_sessions WHERE id = $1;",
        {std::to_string(id)}
    );
    return res.affectedRows() > 0;
}

domain::WorkoutSet PgWorkoutRepository::addSet(const domain::WorkoutSet& set) {
    PgResult res = conn_.executeParams(
        "INSERT INTO workout_sets (session_id, exercise_id, weight_kg, reps) "
        "VALUES ($1, $2, $3, $4) "
        "RETURNING id, session_id, exercise_id, weight_kg::float8, reps;",
        {
            std::to_string(set.sessionId()),
            std::to_string(set.exerciseId()),
            formatDouble(set.weightKg()),
            std::to_string(set.reps())
        }
    );

    return domain::WorkoutSet(
        res.getInt(0, 0),
        res.getInt(0, 1),
        res.getInt(0, 2),
        res.getDouble(0, 3),
        res.getInt(0, 4)
    );
}

std::vector<domain::WorkoutSet> PgWorkoutRepository::findSetsBySession(int sessionId) {
    PgResult res = conn_.executeParams(
        "SELECT id, session_id, exercise_id, weight_kg::float8, reps "
        "FROM workout_sets WHERE session_id = $1 ORDER BY id ASC;",
        {std::to_string(sessionId)}
    );

    std::vector<domain::WorkoutSet> sets;
    const int count = res.rowCount();
    sets.reserve(static_cast<std::size_t>(count));

    for (int i = 0; i < count; ++i) {
        sets.emplace_back(
            res.getInt(i, 0),
            res.getInt(i, 1),
            res.getInt(i, 2),
            res.getDouble(i, 3),
            res.getInt(i, 4)
        );
    }

    return sets;
}

std::vector<domain::WorkoutSet> PgWorkoutRepository::findSetsByExercise(int exerciseId) {
    PgResult res = conn_.executeParams(
        "SELECT id, session_id, exercise_id, weight_kg::float8, reps "
        "FROM workout_sets WHERE exercise_id = $1 ORDER BY id ASC;",
        {std::to_string(exerciseId)}
    );

    std::vector<domain::WorkoutSet> sets;
    const int count = res.rowCount();
    sets.reserve(static_cast<std::size_t>(count));

    for (int i = 0; i < count; ++i) {
        sets.emplace_back(
            res.getInt(i, 0),
            res.getInt(i, 1),
            res.getInt(i, 2),
            res.getDouble(i, 3),
            res.getInt(i, 4)
        );
    }

    return sets;
}

bool PgWorkoutRepository::removeSet(int setId) {
    PgResult res = conn_.executeParams(
        "DELETE FROM workout_sets WHERE id = $1;",
        {std::to_string(setId)}
    );
    return res.affectedRows() > 0;
}

GlobalStats PgWorkoutRepository::getGlobalStats() {
    PgResult res = conn_.executeParams(
        "SELECT "
        "  (SELECT COUNT(*) FROM workout_sessions), "
        "  (SELECT COUNT(*) FROM workout_sets), "
        "  COALESCE((SELECT SUM(weight_kg * reps)::float8 FROM workout_sets), 0.0);"
    );

    GlobalStats stats;
    stats.totalSessions = res.getSizeT(0, 0);
    stats.totalSets = res.getSizeT(0, 1);
    stats.totalTonnageKg = res.getDouble(0, 2);
    return stats;
}

} // namespace repository
