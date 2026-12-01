#pragma once

#include "repository/IWorkoutRepository.h"
#include "repository/PgConnection.h"

namespace repository {

class PgWorkoutRepository : public IWorkoutRepository {
public:
    explicit PgWorkoutRepository(PgConnection& connection);

    domain::WorkoutSession createSession(const domain::WorkoutSession& session) override;
    std::optional<domain::WorkoutSession> findSessionById(int id) override;
    std::vector<domain::WorkoutSession> findAllSessions() override;
    bool updateSession(const domain::WorkoutSession& session) override;
    bool removeSession(int id) override;

    domain::WorkoutSet addSet(const domain::WorkoutSet& set) override;
    std::vector<domain::WorkoutSet> findSetsBySession(int sessionId) override;
    std::vector<domain::WorkoutSet> findSetsByExercise(int exerciseId) override;
    bool removeSet(int setId) override;

    GlobalStats getGlobalStats() override;

private:
    PgConnection& conn_;
};

} // namespace repository
