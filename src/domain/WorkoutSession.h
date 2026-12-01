#pragma once

#include <string>

namespace domain {

class WorkoutSession {
public:
    WorkoutSession(int id, std::string date, int durationMinutes, std::string notes = "");

    int id() const noexcept { return id_; }
    const std::string& date() const noexcept { return date_; }
    int durationMinutes() const noexcept { return durationMinutes_; }
    const std::string& notes() const noexcept { return notes_; }

    void updateDate(const std::string& newDate);
    void updateDuration(int newDurationMinutes);
    void updateNotes(const std::string& newNotes);

private:
    static std::string validateDate(const std::string& value);
    static int validateDuration(int minutes);

    int id_;
    std::string date_;
    int durationMinutes_;
    std::string notes_;
};

} // namespace domain
