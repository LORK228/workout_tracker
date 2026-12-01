#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "domain/Exercise.h"
#include "domain/WorkoutSession.h"
#include "domain/WorkoutSet.h"
#include "repository/IExerciseRepository.h"
#include "repository/IWorkoutRepository.h"

namespace service {

struct SetView {
    domain::WorkoutSet set;
    std::string exerciseName;
};

struct SessionDetails {
    domain::WorkoutSession session;
    std::vector<SetView> sets;
    double totalTonnageKg = 0.0;
};

struct ExerciseProgress {
    domain::Exercise exercise;
    std::size_t totalSets = 0;
    std::size_t totalReps = 0;
    double totalTonnageKg = 0.0;
    double maxWeightKg = 0.0;
    double bestEstimated1RM = 0.0;
};

class WorkoutService {
public:
    WorkoutService(repository::IExerciseRepository& exerciseRepo,
                   repository::IWorkoutRepository& workoutRepo);

    // Exercises CRUD
    domain::Exercise createExercise(const std::string& name, const std::string& muscleGroup);
    std::vector<domain::Exercise> listExercises();
    domain::Exercise updateExercise(int id, const std::string& newName, const std::string& newMuscleGroup);
    void deleteExercise(int id);

    // Sessions CRUD
    domain::WorkoutSession createSession(const std::string& date, int durationMinutes, const std::string& notes);
    std::vector<domain::WorkoutSession> listSessions();
    SessionDetails getSessionDetails(int sessionId);
    domain::WorkoutSession updateSession(int sessionId,
                                         const std::string& newDate,
                                         int newDurationMinutes,
                                         const std::string& newNotes);
    void deleteSession(int sessionId);

    // Sets & Analytics
    domain::WorkoutSet addSetToSession(int sessionId, int exerciseId, double weightKg, int reps);
    void deleteSet(int setId);
    ExerciseProgress getExerciseProgress(int exerciseId);
    repository::GlobalStats getGlobalStats();

private:
    repository::IExerciseRepository& exerciseRepo_;
    repository::IWorkoutRepository& workoutRepo_;
};

} // namespace service
