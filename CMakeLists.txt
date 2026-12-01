cmake_minimum_required(VERSION 3.14)
project(workout_tracker LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)
find_package(PostgreSQL REQUIRED)

add_library(workout_core STATIC
    src/config/DbConfig.cpp
    src/domain/Exercise.cpp
    src/domain/WorkoutSession.cpp
    src/domain/WorkoutSet.cpp
    src/repository/PgConnection.cpp
    src/repository/PgExerciseRepository.cpp
    src/repository/PgWorkoutRepository.cpp
    src/service/WorkoutService.cpp
    src/service/StatsMonitor.cpp
    src/cli/ConsoleApp.cpp
)

target_include_directories(workout_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${PostgreSQL_INCLUDE_DIRS}
)

target_link_libraries(workout_core PUBLIC
    ${PostgreSQL_LIBRARIES}
    Threads::Threads
)

if(MSVC)
    target_compile_options(workout_core PRIVATE /W4)
else()
    target_compile_options(workout_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(workout_tracker src/main.cpp)
target_link_libraries(workout_tracker PRIVATE workout_core)

enable_testing()
find_package(GTest REQUIRED)

add_executable(workout_tests tests/WorkoutServiceTest.cpp)
target_link_libraries(workout_tests PRIVATE
    workout_core
    GTest::gtest_main
)
add_test(NAME WorkoutUnitTests COMMAND workout_tests)
