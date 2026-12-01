#pragma once

namespace domain {

class WorkoutSet {
public:
    WorkoutSet(int id, int sessionId, int exerciseId, double weightKg, int reps);

    int id() const noexcept { return id_; }
    int sessionId() const noexcept { return sessionId_; }
    int exerciseId() const noexcept { return exerciseId_; }
    double weightKg() const noexcept { return weightKg_; }
    int reps() const noexcept { return reps_; }

    void updatePerformance(double newWeightKg, int newReps);

    double tonnage() const noexcept;
    double estimatedOneRepMax() const noexcept;

private:
    static int validatePositiveId(int value, const char* fieldName);
    static double validateWeight(double weightKg);
    static int validateReps(int reps);

    int id_;
    int sessionId_;
    int exerciseId_;
    double weightKg_;
    int reps_;
};

} // namespace domain
