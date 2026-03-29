#include "../include/kvstore.h"
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>

// ── helpers ──────────────────────────────────────────────────────────────────
void pass(const char* name) { std::cout << "  [PASS] " << name << "\n"; }

// ── tests ────────────────────────────────────────────────────────────────────
void test_set_get() {
    KVStore kv;
    kv.set("name", "qualcomm");
    assert(kv.get("name").value() == "qualcomm");
    pass("SET / GET");
}

void test_get_missing() {
    KVStore kv;
    assert(!kv.get("ghost").has_value());
    pass("GET missing key → nullopt");
}

void test_del() {
    KVStore kv;
    kv.set("x", "1");
    assert(kv.del("x") == true);
    assert(kv.del("x") == false);
    assert(!kv.get("x").has_value());
    pass("DEL");
}

void test_exists() {
    KVStore kv;
    kv.set("k", "v");
    assert(kv.exists("k"));
    assert(!kv.exists("nope"));
    pass("EXISTS");
}

void test_overwrite() {
    KVStore kv;
    kv.set("k", "first");
    kv.set("k", "second");
    assert(kv.get("k").value() == "second");
    pass("SET overwrites");
}

void test_ttl_expiry() {
    KVStore kv;
    kv.set("temp", "bye", 1);  // expires in 1 second
    assert(kv.get("temp").has_value());
    std::this_thread::sleep_for(std::chrono::milliseconds(1200));
    assert(!kv.get("temp").has_value());  // should be gone
    pass("TTL expiry (lazy delete)");
}

void test_dbsize() {
    KVStore kv;
    kv.set("a", "1");
    kv.set("b", "2");
    kv.set("c", "3");
    assert(kv.dbsize() == 3);
    kv.del("a");
    assert(kv.dbsize() == 2);
    pass("DBSIZE");
}

void test_concurrent_writes() {
    KVStore kv;
    const int N = 100;
    std::vector<std::thread> threads;

    for (int i = 0; i < N; ++i) {
        threads.emplace_back([&kv, i]() {
            kv.set("key" + std::to_string(i), std::to_string(i));
        });
    }
    for (auto& t : threads) t.join();

    assert(kv.dbsize() == N);
    pass("Concurrent writes (100 threads, no data race)");
}

void test_concurrent_read_write() {
    KVStore kv;
    kv.set("shared", "0");

    std::atomic<int> errors{0};
    std::vector<std::thread> threads;

    // 5 writers
    for (int i = 0; i < 5; ++i) {
        threads.emplace_back([&kv, i, &errors]() {
            for (int j = 0; j < 20; ++j) {
                try { kv.set("shared", std::to_string(i * 100 + j)); }
                catch (...) { ++errors; }
            }
        });
    }
    // 5 readers
    for (int i = 0; i < 5; ++i) {
        threads.emplace_back([&kv, &errors]() {
            for (int j = 0; j < 20; ++j) {
                try { kv.get("shared"); }
                catch (...) { ++errors; }
            }
        });
    }

    for (auto& t : threads) t.join();
    assert(errors == 0);
    pass("Concurrent reads + writes (no crash / exception)");
}

// ── main ─────────────────────────────────────────────────────────────────────
int main() {
    std::cout << "\n===== KVStore Unit Tests =====\n\n";
    test_set_get();
    test_get_missing();
    test_del();
    test_exists();
    test_overwrite();
    test_ttl_expiry();
    test_dbsize();
    test_concurrent_writes();
    test_concurrent_read_write();
    std::cout << "\nAll tests passed ✓\n\n";
    return 0;
}
