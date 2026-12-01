#pragma once

#include <string>

#include "service/StatsMonitor.h"
#include "service/WorkoutService.h"

namespace cli {

class ConsoleApp {
public:
    ConsoleApp(service::WorkoutService& workoutService,
               service::StatsMonitor& statsMonitor);

    void run();

private:
    void printMenu() const;

    void handleCreateExercise();
    void handleListExercises();
    void handleUpdateExercise();
    void handleDeleteExercise();

    void handleCreateSession();
    void handleListSessions();
    void handleViewSessionDetails();
    void handleUpdateSession();
    void handleDeleteSession();

    void handleAddSet();
    void handleDeleteSet();
    void handleExerciseProgress();
    void handleShowStats();

    static std::string readLine(const std::string& prompt);
    static int readInt(const std::string& prompt);
    static double readDouble(const std::string& prompt);

    service::WorkoutService& service_;
    service::StatsMonitor& monitor_;
};

} // namespace cli
