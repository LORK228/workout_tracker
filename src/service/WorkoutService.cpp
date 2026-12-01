#include "service/WorkoutService.h"
#include "domain/DomainError.h"

#include <algorithm>
#include <unordered_map>

namespace service {

WorkoutService::WorkoutService(repository::IExerciseRepository& exerciseRepo,
                               repository::IWorkoutRepository& workoutRepo)
    : exerciseRepo_(exerciseRepo),
      workoutRepo_(workoutRepo) {}

domain::Exercise WorkoutService::createExercise(const std::string& name,
                                                const std::string& muscleGroup) {
    domain::Exercise draft(0, name, muscleGroup);
    return exerciseRepo_.create(draft);
}

std::vector<domain::Exercise> WorkoutService::listExercises() {
    return exerciseRepo_.findAll();
}

domain::Exercise WorkoutService::updateExercise(int id,
                                                const std::string& newName,
                                                const std::string& newMuscleGroup) {
    auto existing = exerciseRepo_.findById(id);
    if (!existing) {
        throw domain::DomainError("Exercise with ID " + std::to_string(id) + " not found.");
    }

    existing->rename(newName);
    existing->changeMuscleGroup(newMuscleGroup);

    if (!exerciseRepo_.update(*existing)) {
        throw domain::DomainError("Failed to update exercise with ID " + std::to_string(id) + ".");
    }
    return *existing;
}

void WorkoutService::deleteExercise(int id) {
    if (!exerciseRepo_.findById(id)) {
        throw domain::DomainError("Exercise with ID " + std::to_string(id) + " not found.");
    }
    if (!exerciseRepo_.remove(id)) {
        throw domain::DomainError("Failed to delete exercise with ID " + std::to_string(id) + ".");
    }
}

domain::WorkoutSession WorkoutService::createSession(const std::string& date,
                                                     int durationMinutes,
                                                     const std::string& notes) {
    domain::WorkoutSession draft(0, date, durationMinutes, notes);
    return workoutRepo_.createSession(draft);
}

std::vector<domain::WorkoutSession> WorkoutService::listSessions() {
    return workoutRepo_.findAllSessions();
}

SessionDetails WorkoutService::getSessionDetails(int sessionId) {
    auto session = workoutRepo_.findSessionById(sessionId);
    if (!session) {
        throw domain::DomainError("Workout session with ID " + std::to_string(sessionId) + " not found.");
    }

    const auto rawSets = workoutRepo_.findSetsBySession(sessionId);
    const auto allExercises = exerciseRepo_.findAll();

    std::unordered_map<int, std::string> exerciseNames;
    exerciseNames.reserve(allExercises.size());
    for (const auto& ex : allExercises) {
        exerciseNames.emplace(ex.id(), ex.name());
    }

    SessionDetails details{*session, {}, 0.0};
    details.sets.reserve(rawSets.size());

    for (const auto& s : rawSets) {
        const auto it = exerciseNames.find(s.exerciseId());
        const std::string name = (it != exerciseNames.end())
            ? it->second
            : ("Exercise #" + std::to_string(s.exerciseId()));

        details.totalTonnageKg += s.tonnage();
        details.sets.push_back(SetView{s, name});
    }

    return details;
}

domain::WorkoutSession WorkoutService::updateSession(int sessionId,
                                                     const std::string& newDate,
                                                     int newDurationMinutes,
                                                     const std::string& newNotes) {
    auto existing = workoutRepo_.findSessionById(sessionId);
    if (!existing) {
        throw domain::DomainError("Workout session with ID " + std::to_string(sessionId) + " not found.");
    }

    existing->updateDate(newDate);
    existing->updateDuration(newDurationMinutes);
    existing->updateNotes(newNotes);

    if (!workoutRepo_.updateSession(*existing)) {
        throw domain::DomainError("Failed to update workout session with ID " + std::to_string(sessionId) + ".");
    }
    return *existing;
}

void WorkoutService::deleteSession(int sessionId) {
    if (!workoutRepo_.findSessionById(sessionId)) {
        throw domain::DomainError("Workout session with ID " + std::to_string(sessionId) + " not found.");
    }
    if (!workoutRepo_.removeSession(sessionId)) {
        throw domain::DomainError("Failed to delete workout session with ID " + std::to_string(sessionId) + ".");
    }
}

domain::WorkoutSet WorkoutService::addSetToSession(int sessionId,
                                                   int exerciseId,
                                                   double weightKg,
                                                   int reps) {
    if (!workoutRepo_.findSessionById(sessionId)) {
        throw domain::DomainError("Workout session with ID " + std::to_string(sessionId) + " does not exist.");
    }
    if (!exerciseRepo_.findById(exerciseId)) {
        throw domain::DomainError("Exercise with ID " + std::to_string(exerciseId) + " does not exist.");
    }

    domain::WorkoutSet draft(0, sessionId, exerciseId, weightKg, reps);
    return workoutRepo_.addSet(draft);
}

void WorkoutService::deleteSet(int setId) {
    if (!workoutRepo_.removeSet(setId)) {
        throw domain::DomainError("Workout set with ID " + std::to_string(setId) + " not found.");
    }
}

ExerciseProgress WorkoutService::getExerciseProgress(int exerciseId) {
    auto exercise = exerciseRepo_.findById(exerciseId);
    if (!exercise) {
        throw domain::DomainError("Exercise with ID " + std::to_string(exerciseId) + " not found.");
    }

    const auto sets = workoutRepo_.findSetsByExercise(exerciseId);
    ExerciseProgress progress{*exercise, 0, 0, 0.0, 0.0, 0.0};

    for (const auto& s : sets) {
        ++progress.totalSets;
        progress.totalReps += static_cast<std::size_t>(s.reps());
        progress.totalTonnageKg += s.tonnage();
        progress.maxWeightKg = std::max(progress.maxWeightKg, s.weightKg());
        progress.bestEstimated1RM = std::max(progress.bestEstimated1RM, s.estimatedOneRepMax());
    }

    return progress;
}

repository::GlobalStats WorkoutService::getGlobalStats() {
    return workoutRepo_.getGlobalStats();
}

} // namespace service
