#pragma once

#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

#include "repository/IWorkoutRepository.h"

namespace service {

struct StatsSnapshot {
    repository::GlobalStats stats;
    std::string lastUpdated;
    std::string lastError;
    bool ready = false;
};

class StatsMonitor {
public:
    using StatsFetcher = std::function<repository::GlobalStats()>;

    StatsMonitor(StatsFetcher fetcher,
                 std::chrono::seconds interval = std::chrono::seconds(10));
    ~StatsMonitor();

    StatsMonitor(const StatsMonitor&) = delete;
    StatsMonitor& operator=(const StatsMonitor&) = delete;

    void start();
    void stop();
    void triggerRefresh();
    StatsSnapshot getSnapshot() const;

private:
    void run();
    void refreshOnce();
    static std::string currentTimestamp();

    StatsFetcher fetcher_;
    std::chrono::seconds interval_;

    mutable std::mutex dataMutex_;
    StatsSnapshot snapshot_;

    std::mutex cvMutex_;
    std::condition_variable cv_;
    bool running_ = false;
    bool refreshRequested_ = false;
    std::thread worker_;
};

} // namespace service
