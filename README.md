# Workout Tracker (C++17 + PostgreSQL)

Консольный дневник силовых тренировок с учётом упражнений, тренировочных сессий, подходов, расчётом тоннажа и расчётного максимума на 1 повторение (1RM по формуле Эпли).

## Архитектура

- `src/domain/` — сущности предметной области (`Exercise`, `WorkoutSession`, `WorkoutSet`) с инкапсуляцией и проверкой инвариантов.
- `src/repository/` — интерфейсы репозиториев (`IExerciseRepository`, `IWorkoutRepository`) и реализация для PostgreSQL через `libpq` (`PgConnection`, `PgExerciseRepository`, `PgWorkoutRepository`) с параметризованными запросами (`PQexecParams`).
- `src/service/` — бизнес-логика (`WorkoutService`) и фоновый поток периодического обновления сводной статистики (`StatsMonitor` на `std::thread` и `std::condition_variable`).
- `src/cli/` — консольный интерфейс (`ConsoleApp`) с валидацией ввода.
- `src/config/` — загрузка параметров подключения из переменных окружения или `.env` (`DbConfig`).
- `tests/` — юнит-тесты бизнес-логики и доменной модели на GoogleTest.

## Требования и зависимости

- Компилятор с поддержкой **C++17** (GCC 9+, Clang 10+, MSVC 2019+)
- **CMake** >= 3.14
- **PostgreSQL** (сервер и клиентская библиотека `libpq-dev`)
- **GoogleTest** (`libgtest-dev`, для сборки и запуска тестов)

Установка зависимостей в Ubuntu / Debian / WSL:

```bash
sudo apt update
sudo apt install -y build-essential cmake libpq-dev libgtest-dev postgresql
```

## Настройка базы данных

1. Запустите PostgreSQL и создайте пользователя и базу данных:

```bash
sudo service postgresql start
sudo -u postgres psql -c "CREATE USER workout_user WITH PASSWORD 'workout_pass';"
sudo -u postgres psql -c "CREATE DATABASE workout_tracker OWNER workout_user;"
```

2. Примените SQL-скрипт инициализации схемы:

```bash
PGPASSWORD=workout_pass psql -h localhost -U workout_user -d workout_tracker -f sql/init.sql
```

3. Настройте параметры подключения через `.env` (или переменные окружения `DB_HOST`, `DB_PORT`, `DB_NAME`, `DB_USER`, `DB_PASSWORD`):

```bash
cp .env.example .env
```

## Сборка и запуск

```bash
mkdir -p build && cd build
cmake ..
cmake --build .
```

Запуск приложения (из корневой директории проекта, где расположен `.env`):

```bash
./build/workout_tracker
```

Запуск юнит-тестов:

```bash
cd build
ctest --output-on-failure
```
