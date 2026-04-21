#pragma once

#include "core/types.h"
#include <memory>
#include <string>

namespace sentinel {

class DataSync {
public:
    struct Config {
        std::string db_path = "sync_queue.db";
        int max_retry_count = 5;
        int retry_interval_sec = 30;
    };

    explicit DataSync(Config config = {});
    ~DataSync();

    bool Initialize();

    // Queue a finding for upload (persisted to SQLite WAL)
    bool QueueFinding(const AnomalyReport& report);

    // Attempt to drain the queue (call when connectivity is available)
    int DrainQueue();

    int PendingCount() const;

private:
    Config config_;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace sentinel
