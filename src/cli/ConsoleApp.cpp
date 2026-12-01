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
              << "    ДНЕВНИК ТРЕНИРОВОК (C++17 + PG)\n"
              << "==========================================\n";

    while (true) {
        printMenu();
        int choice = -1;
        try {
            choice = readInt("Выберите действие: ");
        } catch (const std::exception& ex) {
            std::cout << "Ошибка ввода: " << ex.what() << "\n";
            if (std::cin.eof()) {
                break;
            }
            continue;
        }

        if (choice == 0) {
            std::cout << "Остановка фонового мониторинга и выход...\n";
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
                    std::cout << "Неизвестный пункт меню. Введите число от 0 до 13.\n";
                    break;
            }
        } catch (const domain::DomainError& ex) {
            std::cout << "[Ошибка валидации] " << ex.what() << "\n";
        } catch (const repository::RepositoryError& ex) {
            std::cout << "[Ошибка БД] " << ex.what() << "\n";
        } catch (const std::exception& ex) {
            std::cout << "[Ошибка] " << ex.what() << "\n";
        }
    }
}

void ConsoleApp::printMenu() const {
    std::cout << "\n--- Упражнения ---\n"
              << "  1. Добавить упражнение\n"
              << "  2. Список упражнений\n"
              << "  3. Изменить упражнение\n"
              << "  4. Удалить упражнение\n"
              << "--- Тренировочные сессии ---\n"
              << "  5. Создать тренировку\n"
              << "  6. Список тренировок\n"
              << "  7. Подробности тренировки и подходы\n"
              << "  8. Изменить тренировку\n"
              << "  9. Удалить тренировку\n"
              << "--- Подходы и аналитика ---\n"
              << " 10. Добавить подход в тренировку\n"
              << " 11. Удалить подход\n"
              << " 12. Прогресс по упражнению (1RM и тоннаж)\n"
              << " 13. Общая сводка (БД и фоновый кэш)\n"
              << "  0. Выход\n";
}

void ConsoleApp::handleCreateExercise() {
    const std::string name = readLine("Название упражнения: ");
    const std::string group = readLine("Группа мышц: ");
    const auto created = service_.createExercise(name, group);
    std::cout << "Создано упражнение #" << created.id()
              << ": " << created.name() << " [" << created.muscleGroup() << "]\n";
}

void ConsoleApp::handleListExercises() {
    const auto items = service_.listExercises();
    if (items.empty()) {
        std::cout << "Упражнения не найдены.\n";
        return;
    }
    std::cout << "\nID | Название | Группа мышц\n"
              << "------------------------------------------\n";
    for (const auto& ex : items) {
        std::cout << ex.id() << " | " << ex.name() << " | " << ex.muscleGroup() << "\n";
    }
}

void ConsoleApp::handleUpdateExercise() {
    const int id = readInt("ID упражнения для изменения: ");
    const std::string name = readLine("Новое название упражнения: ");
    const std::string group = readLine("Новая группа мышц: ");
    const auto updated = service_.updateExercise(id, name, group);
    std::cout << "Обновлено упражнение #" << updated.id()
              << ": " << updated.name() << " [" << updated.muscleGroup() << "]\n";
}

void ConsoleApp::handleDeleteExercise() {
    const int id = readInt("ID упражнения для удаления: ");
    service_.deleteExercise(id);
    std::cout << "Удалено упражнение #" << id << ".\n";
}

void ConsoleApp::handleCreateSession() {
    const std::string date = readLine("Дата тренировки (ГГГГ-ММ-ДД): ");
    const int duration = readInt("Длительность (в минутах): ");
    const std::string notes = readLine("Заметки (необязательно): ");
    const auto created = service_.createSession(date, duration, notes);
    monitor_.triggerRefresh();
    std::cout << "Создана тренировка #" << created.id()
              << " от " << created.date() << " (" << created.durationMinutes() << " мин)\n";
}

void ConsoleApp::handleListSessions() {
    const auto sessions = service_.listSessions();
    if (sessions.empty()) {
        std::cout << "Тренировки не найдены.\n";
        return;
    }
    std::cout << "\nID | Дата | Длительность | Заметки\n"
              << "--------------------------------------------------\n";
    for (const auto& s : sessions) {
        std::cout << s.id() << " | " << s.date()
                  << " | " << s.durationMinutes() << " мин | " << s.notes() << "\n";
    }
}

void ConsoleApp::handleViewSessionDetails() {
    const int id = readInt("ID тренировки: ");
    const auto details = service_.getSessionDetails(id);

    std::cout << "\nТренировка #" << details.session.id()
              << " | Дата: " << details.session.date()
              << " | Длительность: " << details.session.durationMinutes() << " мин\n"
              << "Заметки: " << (details.session.notes().empty() ? "(нет)" : details.session.notes()) << "\n";

    if (details.sets.empty()) {
        std::cout << "В этой тренировке пока нет подходов.\n";
        return;
    }

    std::cout << "\nID подхода | Упражнение | Вес (кг) | Повт. | Тоннаж (кг) | Расч. 1RM (кг)\n"
              << "---------------------------------------------------------------------------\n";
    std::cout << std::fixed << std::setprecision(2);
    for (const auto& item : details.sets) {
        std::cout << item.set.id() << " | "
                  << item.exerciseName << " | "
                  << item.set.weightKg() << " | "
                  << item.set.reps() << " | "
                  << item.set.tonnage() << " | "
                  << item.set.estimatedOneRepMax() << "\n";
    }
    std::cout << "Суммарный тоннаж тренировки: " << details.totalTonnageKg << " кг\n";
}

void ConsoleApp::handleUpdateSession() {
    const int id = readInt("ID тренировки для изменения: ");
    const std::string date = readLine("Новая дата (ГГГГ-ММ-ДД): ");
    const int duration = readInt("Новая длительность (в минутах): ");
    const std::string notes = readLine("Новые заметки: ");
    const auto updated = service_.updateSession(id, date, duration, notes);
    std::cout << "Обновлена тренировка #" << updated.id() << ".\n";
}

void ConsoleApp::handleDeleteSession() {
    const int id = readInt("ID тренировки для удаления: ");
    service_.deleteSession(id);
    monitor_.triggerRefresh();
    std::cout << "Удалена тренировка #" << id << ".\n";
}

void ConsoleApp::handleAddSet() {
    const int sessionId = readInt("ID тренировки: ");
    const int exerciseId = readInt("ID упражнения: ");
    const double weight = readDouble("Вес (кг): ");
    const int reps = readInt("Количество повторений: ");
    const auto created = service_.addSetToSession(sessionId, exerciseId, weight, reps);
    monitor_.triggerRefresh();
    std::cout << std::fixed << std::setprecision(2)
              << "Добавлен подход #" << created.id()
              << " (тоннаж: " << created.tonnage()
              << " кг, расч. 1RM: " << created.estimatedOneRepMax() << " кг)\n";
}

void ConsoleApp::handleDeleteSet() {
    const int setId = readInt("ID подхода для удаления: ");
    service_.deleteSet(setId);
    monitor_.triggerRefresh();
    std::cout << "Удалён подход #" << setId << ".\n";
}

void ConsoleApp::handleExerciseProgress() {
    const int exerciseId = readInt("ID упражнения: ");
    const auto progress = service_.getExerciseProgress(exerciseId);

    std::cout << std::fixed << std::setprecision(2)
              << "\nПрогресс по упражнению: " << progress.exercise.name()
              << " [" << progress.exercise.muscleGroup() << "]\n"
              << "  Всего подходов:      " << progress.totalSets << "\n"
              << "  Всего повторений:    " << progress.totalReps << "\n"
              << "  Общий тоннаж:        " << progress.totalTonnageKg << " кг\n"
              << "  Максимальный вес:    " << progress.maxWeightKg << " кг\n"
              << "  Лучший расч. 1RM:    " << progress.bestEstimated1RM << " кг\n";
}

void ConsoleApp::handleShowStats() {
    const auto live = service_.getGlobalStats();
    const auto cached = monitor_.getSnapshot();

    std::cout << std::fixed << std::setprecision(2)
              << "\n[Актуальная статистика из БД]\n"
              << "  Тренировок:          " << live.totalSessions << "\n"
              << "  Подходов:            " << live.totalSets << "\n"
              << "  Общий тоннаж:        " << live.totalTonnageKg << " кг\n";

    std::cout << "\n[Снимок фонового мониторинга]\n";
    if (cached.ready) {
        std::cout << "  Обновлено:           " << cached.lastUpdated << "\n"
                  << "  Тренировок:          " << cached.stats.totalSessions << "\n"
                  << "  Подходов:            " << cached.stats.totalSets << "\n"
                  << "  Общий тоннаж:        " << cached.stats.totalTonnageKg << " кг\n";
    } else {
        std::cout << "  Снимок ещё не готов.\n";
    }
    if (!cached.lastError.empty()) {
        std::cout << "  Последнее предупреждение потока: " << cached.lastError << "\n";
    }
}

std::string ConsoleApp::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw std::runtime_error("Достигнут конец входного потока.");
    }
    return trim(line);
}

int ConsoleApp::readInt(const std::string& prompt) {
    const std::string raw = readLine(prompt);
    if (raw.empty()) {
        throw std::invalid_argument("Ожидалось целое число.");
    }
    std::size_t pos = 0;
    int value = 0;
    try {
        value = std::stoi(raw, &pos);
    } catch (...) {
        throw std::invalid_argument("Некорректное целое число: '" + raw + "'.");
    }
    if (pos != raw.size()) {
        throw std::invalid_argument("Лишние символы в целом числе: '" + raw + "'.");
    }
    return value;
}

double ConsoleApp::readDouble(const std::string& prompt) {
    std::string raw = readLine(prompt);
    if (raw.empty()) {
        throw std::invalid_argument("Ожидалось число.");
    }
    std::replace(raw.begin(), raw.end(), ',', '.');
    std::size_t pos = 0;
    double value = 0.0;
    try {
        value = std::stod(raw, &pos);
    } catch (...) {
        throw std::invalid_argument("Некорректное число: '" + raw + "'.");
    }
    if (pos != raw.size()) {
        throw std::invalid_argument("Лишние символы в числе: '" + raw + "'.");
    }
    return value;
}

} // namespace cli
