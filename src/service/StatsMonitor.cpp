#include "service/StatsMonitor.h"
#include "repository/PgConnection.h"
#include "repository/PgWorkoutRepository.h"

#include <ctime>
#include <exception>
#include <iomanip>
#include <sstream>

namespace service {

StatsMonitor::StatsMonitor(config::DbConfig dbConfig, std::chrono::seconds interval)
    : dbConfig_(std::move(dbConfig)),
      interval_(interval) {}

StatsMonitor::~StatsMonitor() {
    stop();
}

void StatsMonitor::start() {
    std::lock_guard<std::mutex> lock(cvMutex_);
    if (running_) {
        return;
    }
    running_ = true;
    worker_ = std::thread(&StatsMonitor::run, this);
}

void StatsMonitor::stop() {
    {
        std::lock_guard<std::mutex> lock(cvMutex_);
        if (!running_) {
            return;
        }
        running_ = false;
    }
    cv_.notify_all();
    if (worker_.joinable()) {
        worker_.join();
    }
}

void StatsMonitor::triggerRefresh() {
    {
        std::lock_guard<std::mutex> lock(cvMutex_);
        refreshRequested_ = true;
    }
    cv_.notify_one();
}

StatsSnapshot StatsMonitor::getSnapshot() const {
    std::lock_guard<std::mutex> lock(dataMutex_);
    return snapshot_;
}

void StatsMonitor::run() {
    while (true) {
        refreshOnce();

        std::unique_lock<std::mutex> lock(cvMutex_);
        cv_.wait_for(lock, interval_, [this]() {
            return !running_ || refreshRequested_;
        });
        refreshRequested_ = false;

        if (!running_) {
            break;
        }
    }
}

void StatsMonitor::refreshOnce() {
    try {
        repository::PgConnection conn(dbConfig_.toConnectionString());
        repository::PgWorkoutRepository repo(conn);
        const repository::GlobalStats fresh = repo.getGlobalStats();

        std::lock_guard<std::mutex> lock(dataMutex_);
        snapshot_.stats = fresh;
        snapshot_.lastUpdated = currentTimestamp();
        snapshot_.lastError.clear();
        snapshot_.ready = true;
    } catch (const std::exception& ex) {
        std::lock_guard<std::mutex> lock(dataMutex_);
        snapshot_.lastError = ex.what();
    }
}

std::string StatsMonitor::currentTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t nowTime = std::chrono::system_clock::to_time_t(now);
    std::tm tmBuf{};
#if defined(_WIN32)
    localtime_s(&tmBuf, &nowTime);
#else
    localtime_r(&nowTime, &tmBuf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmBuf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

} // namespace service
