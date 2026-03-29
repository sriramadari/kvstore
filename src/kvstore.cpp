#include "kvstore.h"
#include <iostream>
#include <mutex>

KVStore::KVStore() {
    // Background thread to purge expired keys every second
    cleanup_thread_ = std::thread([this]() {
        while (running_) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            cleanup_expired();
        }
    });
}

KVStore::~KVStore() {
    shutdown();
}

void KVStore::shutdown() {
    running_ = false;
    if (cleanup_thread_.joinable())
        cleanup_thread_.join();
}

void KVStore::set(const std::string& key, const std::string& value,
                  std::optional<int> ttl_seconds) {
    std::unique_lock lock(mutex_);  // exclusive write lock

    ValueEntry entry;
    entry.value = value;
    if (ttl_seconds.has_value()) {
        entry.expiry = std::chrono::steady_clock::now()
                     + std::chrono::seconds(*ttl_seconds);
    }
    store_[key] = std::move(entry);
}

std::optional<std::string> KVStore::get(const std::string& key) {
    std::shared_lock lock(mutex_);  // shared read lock (multiple readers OK)

    auto it = store_.find(key);
    if (it == store_.end()) return std::nullopt;

    // Check TTL
    if (it->second.expiry.has_value()) {
        if (std::chrono::steady_clock::now() > *it->second.expiry)
            return std::nullopt;  // expired (lazy delete)
    }
    return it->second.value;
}

bool KVStore::del(const std::string& key) {
    std::unique_lock lock(mutex_);
    return store_.erase(key) > 0;
}

bool KVStore::exists(const std::string& key) {
    std::shared_lock lock(mutex_);
    auto it = store_.find(key);
    if (it == store_.end()) return false;
    if (it->second.expiry.has_value()) {
        return std::chrono::steady_clock::now() <= *it->second.expiry;
    }
    return true;
}

int KVStore::dbsize() {
    std::shared_lock lock(mutex_);
    return static_cast<int>(store_.size());
}

void KVStore::cleanup_expired() {
    std::unique_lock lock(mutex_);
    auto now = std::chrono::steady_clock::now();
    for (auto it = store_.begin(); it != store_.end(); ) {
        if (it->second.expiry.has_value() && now > *it->second.expiry) {
            it = store_.erase(it);
        } else {
            ++it;
        }
    }
}
