#include "domain/WorkoutSession.h"
#include "domain/DomainError.h"

#include <cctype>

namespace domain {

WorkoutSession::WorkoutSession(int id, std::string date, int durationMinutes, std::string notes)
    : id_(id),
      date_(validateDate(date)),
      durationMinutes_(validateDuration(durationMinutes)),
      notes_(std::move(notes)) {}

void WorkoutSession::updateDate(const std::string& newDate) {
    date_ = validateDate(newDate);
}

void WorkoutSession::updateDuration(int newDurationMinutes) {
    durationMinutes_ = validateDuration(newDurationMinutes);
}

void WorkoutSession::updateNotes(const std::string& newNotes) {
    notes_ = newNotes;
}

std::string WorkoutSession::validateDate(const std::string& value) {
    // Expected format: YYYY-MM-DD
    if (value.size() != 10 || value[4] != '-' || value[7] != '-') {
        throw DomainError("Date must be in YYYY-MM-DD format.");
    }
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(value[i])) == 0) {
            throw DomainError("Date must contain digits in YYYY-MM-DD format.");
        }
    }
    const int month = std::stoi(value.substr(5, 2));
    const int day = std::stoi(value.substr(8, 2));
    if (month < 1 || month > 12 || day < 1 || day > 31) {
        throw DomainError("Date contains an invalid month or day.");
    }
    return value;
}

int WorkoutSession::validateDuration(int minutes) {
    if (minutes <= 0 || minutes > 1440) {
        throw DomainError("Workout duration must be between 1 and 1440 minutes.");
    }
    return minutes;
}

} // namespace domain
