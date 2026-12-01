#include "cli/ConsoleApp.h"
#include "domain/DomainError.h"
#include "repository/RepositoryError.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace cli {

namespace {

std::string trim(const std::string& s) {
    const auto first = std::find_if_not(s.begin(), s.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
    if (first == s.end()) {
        return "";
    }
    const auto last = std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) {
        return std::isspace(c) != 0;
    }).base();
    return std::string(first, last);
}

} // namespace

ConsoleApp::ConsoleApp(service::WorkoutService& workoutService,
                       service::StatsMonitor& statsMonitor)
    : service_(workoutService),
      monitor_(statsMonitor) {}

void ConsoleApp::run() {
    std::cout << "==========================================\n"
              << "       WORKOUT TRACKER (C++17 + PG)\n"
              << "==========================================\n";

    while (true) {
        printMenu();
        int choice = -1;
        try {
            choice = readInt("Select action: ");
        } catch (const std::exception& ex) {
            std::cout << "Input error: " << ex.what() << "\n";
            if (std::cin.eof()) {
                break;
            }
            continue;
        }

        if (choice == 0) {
            std::cout << "Stopping background monitor and exiting...\n";
            break;
        }

        try {
            switch (choice) {
                case 1: handleCreateExercise(); break;
                case 2: handleListExercises(); break;
                case 3: handleUpdateExercise(); break;
                case 4: handleDeleteExercise(); break;
                case 5: handleCreateSession(); break;
                case 6: handleListSessions(); break;
                case 7: handleViewSessionDetails(); break;
                case 8: handleUpdateSession(); break;
                case 9: handleDeleteSession(); break;
                case 10: handleAddSet(); break;
                case 11: handleDeleteSet(); break;
                case 12: handleExerciseProgress(); break;
                case 13: handleShowStats(); break;
                default:
                    std::cout << "Unknown menu option. Enter a number from 0 to 13.\n";
                    break;
            }
        } catch (const domain::DomainError& ex) {
            std::cout << "[Validation/Domain Error] " << ex.what() << "\n";
        } catch (const repository::RepositoryError& ex) {
            std::cout << "[Database Error] " << ex.what() << "\n";
        } catch (const std::exception& ex) {
            std::cout << "[Error] " << ex.what() << "\n";
        }
    }
}

void ConsoleApp::printMenu() const {
    std::cout << "\n--- Exercises ---\n"
              << "  1. Add exercise\n"
              << "  2. List exercises\n"
              << "  3. Update exercise\n"
              << "  4. Delete exercise\n"
              << "--- Workout Sessions ---\n"
              << "  5. Create workout session\n"
              << "  6. List workout sessions\n"
              << "  7. View session details & sets\n"
              << "  8. Update workout session\n"
              << "  9. Delete workout session\n"
              << "--- Sets & Analytics ---\n"
              << " 10. Add set to session\n"
              << " 11. Delete set\n"
              << " 12. Exercise progress report (1RM & tonnage)\n"
              << " 13. Overall summary (live & background cache)\n"
              << "  0. Exit\n";
}

void ConsoleApp::handleCreateExercise() {
    const std::string name = readLine("Exercise name: ");
    const std::string group = readLine("Muscle group: ");
    const auto created = service_.createExercise(name, group);
    std::cout << "Created exercise #" << created.id()
              << ": " << created.name() << " [" << created.muscleGroup() << "]\n";
}

void ConsoleApp::handleListExercises() {
    const auto items = service_.listExercises();
    if (items.empty()) {
        std::cout << "No exercises found.\n";
        return;
    }
    std::cout << "\nID | Name | Muscle Group\n"
              << "------------------------------------------\n";
    for (const auto& ex : items) {
        std::cout << ex.id() << " | " << ex.name() << " | " << ex.muscleGroup() << "\n";
    }
}

void ConsoleApp::handleUpdateExercise() {
    const int id = readInt("Exercise ID to update: ");
    const std::string name = readLine("New exercise name: ");
    const std::string group = readLine("New muscle group: ");
    const auto updated = service_.updateExercise(id, name, group);
    std::cout << "Updated exercise #" << updated.id()
              << ": " << updated.name() << " [" << updated.muscleGroup() << "]\n";
}

void ConsoleApp::handleDeleteExercise() {
    const int id = readInt("Exercise ID to delete: ");
    service_.deleteExercise(id);
    std::cout << "Deleted exercise #" << id << ".\n";
}

void ConsoleApp::handleCreateSession() {
    const std::string date = readLine("Session date (YYYY-MM-DD): ");
    const int duration = readInt("Duration (minutes): ");
    const std::string notes = readLine("Notes (optional): ");
    const auto created = service_.createSession(date, duration, notes);
    monitor_.triggerRefresh();
    std::cout << "Created workout session #" << created.id()
              << " on " << created.date() << " (" << created.durationMinutes() << " min)\n";
}

void ConsoleApp::handleListSessions() {
    const auto sessions = service_.listSessions();
    if (sessions.empty()) {
        std::cout << "No workout sessions found.\n";
        return;
    }
    std::cout << "\nID | Date | Duration | Notes\n"
              << "--------------------------------------------------\n";
    for (const auto& s : sessions) {
        std::cout << s.id() << " | " << s.date()
                  << " | " << s.durationMinutes() << " min | " << s.notes() << "\n";
    }
}

void ConsoleApp::handleViewSessionDetails() {
    const int id = readInt("Workout session ID: ");
    const auto details = service_.getSessionDetails(id);

    std::cout << "\nSession #" << details.session.id()
              << " | Date: " << details.session.date()
              << " | Duration: " << details.session.durationMinutes() << " min\n"
              << "Notes: " << (details.session.notes().empty() ? "(none)" : details.session.notes()) << "\n";

    if (details.sets.empty()) {
        std::cout << "No sets recorded in this session.\n";
        return;
    }

    std::cout << "\nSet ID | Exercise | Weight (kg) | Reps | Tonnage (kg) | Est. 1RM (kg)\n"
              << "-----------------------------------------------------------------------\n";
    std::cout << std::fixed << std::setprecision(2);
    for (const auto& item : details.sets) {
        std::cout << item.set.id() << " | "
                  << item.exerciseName << " | "
                  << item.set.weightKg() << " | "
                  << item.set.reps() << " | "
                  << item.set.tonnage() << " | "
                  << item.set.estimatedOneRepMax() << "\n";
    }
    std::cout << "Total session tonnage: " << details.totalTonnageKg << " kg\n";
}

void ConsoleApp::handleUpdateSession() {
    const int id = readInt("Session ID to update: ");
    const std::string date = readLine("New date (YYYY-MM-DD): ");
    const int duration = readInt("New duration (minutes): ");
    const std::string notes = readLine("New notes: ");
    const auto updated = service_.updateSession(id, date, duration, notes);
    std::cout << "Updated session #" << updated.id() << ".\n";
}

void ConsoleApp::handleDeleteSession() {
    const int id = readInt("Session ID to delete: ");
    service_.deleteSession(id);
    monitor_.triggerRefresh();
    std::cout << "Deleted workout session #" << id << ".\n";
}

void ConsoleApp::handleAddSet() {
    const int sessionId = readInt("Session ID: ");
    const int exerciseId = readInt("Exercise ID: ");
    const double weight = readDouble("Weight (kg): ");
    const int reps = readInt("Reps: ");
    const auto created = service_.addSetToSession(sessionId, exerciseId, weight, reps);
    monitor_.triggerRefresh();
    std::cout << std::fixed << std::setprecision(2)
              << "Added set #" << created.id()
              << " (tonnage: " << created.tonnage()
              << " kg, est. 1RM: " << created.estimatedOneRepMax() << " kg)\n";
}

void ConsoleApp::handleDeleteSet() {
    const int setId = readInt("Set ID to delete: ");
    service_.deleteSet(setId);
    monitor_.triggerRefresh();
    std::cout << "Deleted set #" << setId << ".\n";
}

void ConsoleApp::handleExerciseProgress() {
    const int exerciseId = readInt("Exercise ID: ");
    const auto progress = service_.getExerciseProgress(exerciseId);

    std::cout << std::fixed << std::setprecision(2)
              << "\nProgress for: " << progress.exercise.name()
              << " [" << progress.exercise.muscleGroup() << "]\n"
              << "  Total sets:        " << progress.totalSets << "\n"
              << "  Total reps:        " << progress.totalReps << "\n"
              << "  Total tonnage:     " << progress.totalTonnageKg << " kg\n"
              << "  Max weight lifted: " << progress.maxWeightKg << " kg\n"
              << "  Best est. 1RM:     " << progress.bestEstimated1RM << " kg\n";
}

void ConsoleApp::handleShowStats() {
    const auto live = service_.getGlobalStats();
    const auto cached = monitor_.getSnapshot();

    std::cout << std::fixed << std::setprecision(2)
              << "\n[Live Database Stats]\n"
              << "  Sessions:      " << live.totalSessions << "\n"
              << "  Sets:          " << live.totalSets << "\n"
              << "  Total tonnage: " << live.totalTonnageKg << " kg\n";

    std::cout << "\n[Background Monitor Snapshot]\n";
    if (cached.ready) {
        std::cout << "  Last updated:  " << cached.lastUpdated << "\n"
                  << "  Sessions:      " << cached.stats.totalSessions << "\n"
                  << "  Sets:          " << cached.stats.totalSets << "\n"
                  << "  Total tonnage: " << cached.stats.totalTonnageKg << " kg\n";
    } else {
        std::cout << "  Snapshot not ready yet.\n";
    }
    if (!cached.lastError.empty()) {
        std::cout << "  Last worker warning: " << cached.lastError << "\n";
    }
}

std::string ConsoleApp::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw std::runtime_error("End of input stream.");
    }
    return trim(line);
}

int ConsoleApp::readInt(const std::string& prompt) {
    const std::string raw = readLine(prompt);
    if (raw.empty()) {
        throw std::invalid_argument("Expected an integer value.");
    }
    std::size_t pos = 0;
    int value = 0;
    try {
        value = std::stoi(raw, &pos);
    } catch (...) {
        throw std::invalid_argument("Invalid integer: '" + raw + "'.");
    }
    if (pos != raw.size()) {
        throw std::invalid_argument("Unexpected characters in integer: '" + raw + "'.");
    }
    return value;
}

double ConsoleApp::readDouble(const std::string& prompt) {
    std::string raw = readLine(prompt);
    if (raw.empty()) {
        throw std::invalid_argument("Expected a numeric value.");
    }
    std::replace(raw.begin(), raw.end(), ',', '.');
    std::size_t pos = 0;
    double value = 0.0;
    try {
        value = std::stod(raw, &pos);
    } catch (...) {
        throw std::invalid_argument("Invalid number: '" + raw + "'.");
    }
    if (pos != raw.size()) {
        throw std::invalid_argument("Unexpected characters in number: '" + raw + "'.");
    }
    return value;
}

} // namespace cli
