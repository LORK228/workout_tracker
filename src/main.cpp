#include <chrono>
#include <exception>
#include <iostream>

#include "cli/ConsoleApp.h"
#include "config/DbConfig.h"
#include "repository/PgConnection.h"
#include "repository/PgExerciseRepository.h"
#include "repository/PgWorkoutRepository.h"
#include "service/StatsMonitor.h"
#include "service/WorkoutService.h"

int main() {
    try {
        const config::DbConfig dbConfig = config::DbConfig::load(".env");

        repository::PgConnection connection(dbConfig.toConnectionString());
        repository::PgExerciseRepository exerciseRepo(connection);
        repository::PgWorkoutRepository workoutRepo(connection);

        service::WorkoutService workoutService(exerciseRepo, workoutRepo);
        service::StatsMonitor statsMonitor(
            [connStr = dbConfig.toConnectionString()]() {
                repository::PgConnection bgConn(connStr);
                repository::PgWorkoutRepository bgRepo(bgConn);
                return bgRepo.getGlobalStats();
            },
            std::chrono::seconds(10)
        );
        statsMonitor.start();

        cli::ConsoleApp app(workoutService, statsMonitor);
        app.run();

        statsMonitor.stop();
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Критическая ошибка запуска: " << ex.what() << "\n";
        return 1;
    }
}
