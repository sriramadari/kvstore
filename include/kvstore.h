#pragma once

#include <string>
#include <unordered_map>
#include <shared_mutex>
#include <optional>
#include <chrono>
#include <thread>
#include <atomic>

struct ValueEntry {
    std::string value;
    std::optional<std::chrono::steady_clock::time_point> expiry;  // TTL support
};

class KVStore {
public:
    KVStore();
    ~KVStore();

    // Core operations
    void set(const std::string& key, const std::string& value,
             std::optional<int> ttl_seconds = std::nullopt);
    std::optional<std::string> get(const std::string& key);
    bool del(const std::string& key);
    bool exists(const std::string& key);
    int  dbsize();

    // Stops background cleanup thread
    void shutdown();

private:
    std::unordered_map<std::string, ValueEntry> store_;
    mutable std::shared_mutex mutex_;   // readers-writer lock

    // TTL cleanup
    std::thread cleanup_thread_;
    std::atomic<bool> running_{true};
    void cleanup_expired();
};
