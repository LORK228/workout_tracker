#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <optional>
#include <vector>

#include <thread>
#include "domain/DomainError.h"
#include "domain/Exercise.h"
#include "domain/WorkoutSession.h"
#include "domain/WorkoutSet.h"
#include "repository/IExerciseRepository.h"
#include "repository/IWorkoutRepository.h"
#include "service/StatsMonitor.h"
#include "service/WorkoutService.h"

namespace {

class InMemoryExerciseRepository : public repository::IExerciseRepository {
public:
    domain::Exercise create(const domain::Exercise& exercise) override {
        domain::Exercise created(nextId_++, exercise.name(), exercise.muscleGroup());
        items_.push_back(created);
        return created;
    }

    std::optional<domain::Exercise> findById(int id) override {
        for (const auto& item : items_) {
            if (item.id() == id) {
                return item;
            }
        }
        return std::nullopt;
    }

    std::vector<domain::Exercise> findAll() override {
        return items_;
    }

    bool update(const domain::Exercise& exercise) override {
        for (auto& item : items_) {
            if (item.id() == exercise.id()) {
                item = exercise;
                return true;
            }
        }
        return false;
    }

    bool remove(int id) override {
        const auto oldSize = items_.size();
        items_.erase(
            std::remove_if(items_.begin(), items_.end(), [id](const domain::Exercise& e) {
                return e.id() == id;
            }),
            items_.end()
        );
        return items_.size() < oldSize;
    }

private:
    int nextId_ = 1;
    std::vector<domain::Exercise> items_;
};

class InMemoryWorkoutRepository : public repository::IWorkoutRepository {
public:
    domain::WorkoutSession createSession(const domain::WorkoutSession& session) override {
        domain::WorkoutSession created(
            nextSessionId_++,
            session.date(),
            session.durationMinutes(),
            session.notes()
        );
        sessions_.push_back(created);
        return created;
    }

    std::optional<domain::WorkoutSession> findSessionById(int id) override {
        for (const auto& s : sessions_) {
            if (s.id() == id) {
                return s;
            }
        }
        return std::nullopt;
    }

    std::vector<domain::WorkoutSession> findAllSessions() override {
        return sessions_;
    }

    bool updateSession(const domain::WorkoutSession& session) override {
        for (auto& s : sessions_) {
            if (s.id() == session.id()) {
                s = session;
                return true;
            }
        }
        return false;
    }

    bool removeSession(int id) override {
        const auto oldSize = sessions_.size();
        sessions_.erase(
            std::remove_if(sessions_.begin(), sessions_.end(), [id](const domain::WorkoutSession& s) {
                return s.id() == id;
            }),
            sessions_.end()
        );
        sets_.erase(
            std::remove_if(sets_.begin(), sets_.end(), [id](const domain::WorkoutSet& st) {
                return st.sessionId() == id;
            }),
            sets_.end()
        );
        return sessions_.size() < oldSize;
    }

    domain::WorkoutSet addSet(const domain::WorkoutSet& set) override {
        domain::WorkoutSet created(
            nextSetId_++,
            set.sessionId(),
            set.exerciseId(),
            set.weightKg(),
            set.reps()
        );
        sets_.push_back(created);
        return created;
    }

    std::vector<domain::WorkoutSet> findSetsBySession(int sessionId) override {
        std::vector<domain::WorkoutSet> result;
        for (const auto& st : sets_) {
            if (st.sessionId() == sessionId) {
                result.push_back(st);
            }
        }
        return result;
    }

    std::vector<domain::WorkoutSet> findSetsByExercise(int exerciseId) override {
        std::vector<domain::WorkoutSet> result;
        for (const auto& st : sets_) {
            if (st.exerciseId() == exerciseId) {
                result.push_back(st);
            }
        }
        return result;
    }

    bool removeSet(int setId) override {
        const auto oldSize = sets_.size();
        sets_.erase(
            std::remove_if(sets_.begin(), sets_.end(), [setId](const domain::WorkoutSet& st) {
                return st.id() == setId;
            }),
            sets_.end()
        );
        return sets_.size() < oldSize;
    }

    repository::GlobalStats getGlobalStats() override {
        repository::GlobalStats stats;
        stats.totalSessions = sessions_.size();
        stats.totalSets = sets_.size();
        for (const auto& st : sets_) {
            stats.totalTonnageKg += st.tonnage();
        }
        return stats;
    }

private:
    int nextSessionId_ = 1;
    int nextSetId_ = 1;
    std::vector<domain::WorkoutSession> sessions_;
    std::vector<domain::WorkoutSet> sets_;
};

} // namespace

TEST(DomainValidationTest, RejectsInvalidEntities) {
    EXPECT_THROW(domain::Exercise(1, "   ", "Chest"), domain::DomainError);
    EXPECT_THROW(domain::WorkoutSession(1, "2026/12/01", 60, ""), domain::DomainError);
    EXPECT_THROW(domain::WorkoutSession(1, "2026-12-01", 0, ""), domain::DomainError);
    EXPECT_THROW(domain::WorkoutSet(1, 1, 1, -5.0, 10), domain::DomainError);
    EXPECT_THROW(domain::WorkoutSet(1, 1, 1, 100.0, 0), domain::DomainError);
}

TEST(DomainCalculationsTest, CalculatesTonnageAndEpley1RM) {
    domain::WorkoutSet single(1, 1, 1, 140.0, 1);
    EXPECT_DOUBLE_EQ(single.tonnage(), 140.0);
    EXPECT_DOUBLE_EQ(single.estimatedOneRepMax(), 140.0);

    domain::WorkoutSet workingSet(2, 1, 1, 100.0, 6);
    EXPECT_DOUBLE_EQ(workingSet.tonnage(), 600.0);
    EXPECT_NEAR(workingSet.estimatedOneRepMax(), 120.0, 1e-6);
}

TEST(WorkoutServiceTest, ComputesSessionTonnageAndExerciseProgress) {
    InMemoryExerciseRepository exRepo;
    InMemoryWorkoutRepository wkRepo;
    service::WorkoutService svc(exRepo, wkRepo);

    const auto bench = svc.createExercise("Bench Press", "Chest");
    const auto squat = svc.createExercise("Back Squat", "Legs");
    const auto session = svc.createSession("2026-12-01", 75, "Heavy upper/lower");

    svc.addSetToSession(session.id(), bench.id(), 100.0, 5);
    svc.addSetToSession(session.id(), bench.id(), 110.0, 3);
    svc.addSetToSession(session.id(), squat.id(), 140.0, 4);

    const auto details = svc.getSessionDetails(session.id());
    EXPECT_EQ(details.sets.size(), 3u);
    EXPECT_DOUBLE_EQ(details.totalTonnageKg, 500.0 + 330.0 + 560.0);

    const auto progress = svc.getExerciseProgress(bench.id());
    EXPECT_EQ(progress.totalSets, 2u);
    EXPECT_EQ(progress.totalReps, 8u);
    EXPECT_DOUBLE_EQ(progress.totalTonnageKg, 830.0);
    EXPECT_DOUBLE_EQ(progress.maxWeightKg, 110.0);
    EXPECT_NEAR(progress.bestEstimated1RM, 121.0, 1e-6);
}

TEST(WorkoutServiceTest, RejectsSetForMissingSessionOrExercise) {
    InMemoryExerciseRepository exRepo;
    InMemoryWorkoutRepository wkRepo;
    service::WorkoutService svc(exRepo, wkRepo);

    const auto bench = svc.createExercise("Bench Press", "Chest");
    EXPECT_THROW(svc.addSetToSession(999, bench.id(), 80.0, 8), domain::DomainError);

    const auto session = svc.createSession("2026-12-01", 45, "");
    EXPECT_THROW(svc.addSetToSession(session.id(), 999, 80.0, 8), domain::DomainError);
}

TEST(StatsMonitorTest, UpdatesSnapshotAndStopsGracefully) {
    service::StatsMonitor monitor(
        []() {
            return repository::GlobalStats{2, 6, 1500.0};
        },
        std::chrono::seconds(60)
    );
    monitor.start();

    service::StatsSnapshot snap;
    for (int i = 0; i < 100; ++i) {
        snap = monitor.getSnapshot();
        if (snap.ready) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    monitor.stop();
    EXPECT_TRUE(snap.ready);
    EXPECT_EQ(snap.stats.totalSessions, 2u);
    EXPECT_EQ(snap.stats.totalSets, 6u);
    EXPECT_DOUBLE_EQ(snap.stats.totalTonnageKg, 1500.0);
}
