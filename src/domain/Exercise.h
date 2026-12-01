#pragma once

#include <string>

namespace domain {

class Exercise {
public:
    Exercise(int id, std::string name, std::string muscleGroup);

    int id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    const std::string& muscleGroup() const noexcept { return muscleGroup_; }

    void rename(const std::string& newName);
    void changeMuscleGroup(const std::string& newMuscleGroup);

private:
    static std::string validateName(const std::string& value);
    static std::string validateMuscleGroup(const std::string& value);

    int id_;
    std::string name_;
    std::string muscleGroup_;
};

} // namespace domain
