# Thread-Safe In-Memory Key-Value Store (C++)

A lightweight, Redis-inspired key-value store written in C++17.  
Supports concurrent access via a TCP socket interface with TTL-based key expiry.

---

## Features

| Feature | Detail |
|---|---|
| Thread-safe reads | `std::shared_mutex` — multiple readers concurrently |
| Thread-safe writes | Exclusive lock on SET / DEL |
| TTL support | `SET key val EX 30` — key auto-expires after N seconds |
| Background cleanup | Daemon thread purges expired keys every second |
| TCP interface | Text protocol over sockets — connect with `nc` or `telnet` |
| Graceful shutdown | `SIGINT` / `SIGTERM` handled cleanly |

---

## Build

```bash
make        # builds kvstore-server binary
make test   # builds and runs unit tests
make clean  # remove build artifacts
```

Requires: `g++ >= 9`, C++17, POSIX sockets (Linux / macOS).

---

## Run

```bash
./kvstore-server          # starts on default port 7379
./kvstore-server 9000     # custom port
```

---

## Commands

Connect with `nc localhost 7379` and type commands:

```
PING                      → +PONG
SET name qualcomm         → +OK
GET name                  → $qualcomm
SET token abc123 EX 30    → +OK   (expires in 30s)
EXISTS name               → :1
DEL name                  → :1
GET name                  → $nil
DBSIZE                    → :0
```

---

## Architecture

```
main.cpp
  └── Server            (TCP listener, spawns client threads)
        └── KVStore     (core store, readers-writer lock, TTL)
```

### Thread Safety

- **`std::shared_mutex`** allows unlimited concurrent readers (GET, EXISTS, DBSIZE)
- **Exclusive lock** taken only on writes (SET, DEL, cleanup)
- **Atomic `running_` flag** coordinates background thread shutdown

### TTL Strategy

Two-layer expiry:
1. **Lazy delete** — `GET` checks expiry on every read, returns `nil` if expired
2. **Active cleanup** — background thread scans and erases expired entries every 1 second

---

## Design Decisions (Interview talking points)

- Used `std::shared_mutex` over `std::mutex` to avoid read contention — GET is the hot path
- Text protocol (vs binary) keeps the client simple (testable with `nc`) and avoids serialization bugs
- Detached threads per client — simple for this scope; production would use a thread pool
- `std::optional<T>` for GET return value instead of sentinel strings — cleaner API
- `SO_REUSEADDR` on socket prevents "Address already in use" on server restart

---

## Project Structure

```
kvstore/
├── include/
│   ├── kvstore.h       # KVStore class — store + locking + TTL
│   └── server.h        # Server class — socket accept loop + command parser
├── src/
│   ├── kvstore.cpp
│   ├── server.cpp
│   └── main.cpp        # entry point, signal handling
├── tests/
│   └── test_kvstore.cpp  # 9 unit tests (including concurrency tests)
└── Makefile
```
