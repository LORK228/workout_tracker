#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "domain/WorkoutSession.h"
#include "domain/WorkoutSet.h"

namespace repository {

struct GlobalStats {
    std::size_t totalSessions = 0;
    std::size_t totalSets = 0;
    double totalTonnageKg = 0.0;
};

class IWorkoutRepository {
public:
    virtual ~IWorkoutRepository() = default;

    virtual domain::WorkoutSession createSession(const domain::WorkoutSession& session) = 0;
    virtual std::optional<domain::WorkoutSession> findSessionById(int id) = 0;
    virtual std::vector<domain::WorkoutSession> findAllSessions() = 0;
    virtual bool updateSession(const domain::WorkoutSession& session) = 0;
    virtual bool removeSession(int id) = 0;

    virtual domain::WorkoutSet addSet(const domain::WorkoutSet& set) = 0;
    virtual std::vector<domain::WorkoutSet> findSetsBySession(int sessionId) = 0;
    virtual std::vector<domain::WorkoutSet> findSetsByExercise(int exerciseId) = 0;
    virtual bool removeSet(int setId) = 0;

    virtual GlobalStats getGlobalStats() = 0;
};

} // namespace repository
