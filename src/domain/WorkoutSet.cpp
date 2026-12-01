#include "domain/WorkoutSet.h"
#include "domain/DomainError.h"

#include <string>

namespace domain {

WorkoutSet::WorkoutSet(int id, int sessionId, int exerciseId, double weightKg, int reps)
    : id_(id),
      sessionId_(validatePositiveId(sessionId, "Session ID")),
      exerciseId_(validatePositiveId(exerciseId, "Exercise ID")),
      weightKg_(validateWeight(weightKg)),
      reps_(validateReps(reps)) {}

void WorkoutSet::updatePerformance(double newWeightKg, int newReps) {
    const double validWeight = validateWeight(newWeightKg);
    const int validReps = validateReps(newReps);
    weightKg_ = validWeight;
    reps_ = validReps;
}

double WorkoutSet::tonnage() const noexcept {
    return weightKg_ * static_cast<double>(reps_);
}

double WorkoutSet::estimatedOneRepMax() const noexcept {
    if (reps_ == 1) {
        return weightKg_;
    }
    // Epley formula: 1RM = w * (1 + r / 30)
    return weightKg_ * (1.0 + static_cast<double>(reps_) / 30.0);
}

int WorkoutSet::validatePositiveId(int value, const char* fieldName) {
    if (value <= 0) {
        throw DomainError(std::string(fieldName) + " must be positive.");
    }
    return value;
}

double WorkoutSet::validateWeight(double weightKg) {
    if (weightKg < 0.0 || weightKg > 1500.0) {
        throw DomainError("Weight must be between 0 and 1500 kg.");
    }
    return weightKg;
}

int WorkoutSet::validateReps(int reps) {
    if (reps <= 0 || reps > 500) {
        throw DomainError("Reps must be between 1 and 500.");
    }
    return reps;
}

} // namespace domain
