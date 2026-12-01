#include "domain/Exercise.h"
#include "domain/DomainError.h"

#include <algorithm>
#include <cctype>

namespace domain {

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

Exercise::Exercise(int id, std::string name, std::string muscleGroup)
    : id_(id),
      name_(validateName(name)),
      muscleGroup_(validateMuscleGroup(muscleGroup)) {}

void Exercise::rename(const std::string& newName) {
    name_ = validateName(newName);
}

void Exercise::changeMuscleGroup(const std::string& newMuscleGroup) {
    muscleGroup_ = validateMuscleGroup(newMuscleGroup);
}

std::string Exercise::validateName(const std::string& value) {
    std::string cleaned = trim(value);
    if (cleaned.empty()) {
        throw DomainError("Exercise name cannot be empty.");
    }
    if (cleaned.size() > 100) {
        throw DomainError("Exercise name cannot exceed 100 characters.");
    }
    return cleaned;
}

std::string Exercise::validateMuscleGroup(const std::string& value) {
    std::string cleaned = trim(value);
    if (cleaned.empty()) {
        throw DomainError("Muscle group cannot be empty.");
    }
    if (cleaned.size() > 60) {
        throw DomainError("Muscle group cannot exceed 60 characters.");
    }
    return cleaned;
}

} // namespace domain
