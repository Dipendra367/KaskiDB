# KaskiDB

> A relational database engine built from scratch in C++ — with a query parser, hash indexing, persistent storage, and a live HTTP interface you can query from your browser.

---

## What is this?

KaskiDB is a fully functional database engine I built from the ground up in C++. No third-party database libraries. No shortcuts. Every layer — from byte-level file storage to the HTTP server — is handwritten.

It started as an exercise in systems programming and grew into a complete database with a browser-based dashboard you can demo live.

---

## Live Demo

<img width="1910" height="958" alt="Screenshot from 2026-04-27 17-59-01" src="https://github.com/user-attachments/assets/dd57eda7-b691-4303-9143-e2f457890013" />


---

## Architecture

```
Browser (HTML Dashboard)
        ↕  HTTP / JSON
C++ HTTP Server  (httplib / Crow)
        ↕
Query Parser  (Lexer → Tokens → AST)
        ↕
Execution Engine  (CRUD, WHERE, AND)
        ↕
Hash Index Layer  (83x speedup)
        ↕
Persistent Storage  (custom binary format)
```

---

## Features

| Layer | What it does |
|---|---|
| **Query Parser** | Lexer tokenizes raw SQL-like input → AST → execution |
| **WHERE filtering** | Predicate evaluation on arbitrary columns |
| **AND conditions** | Multi-condition compound filters |
| **Full CRUD** | `INSERT`, `SELECT`, `UPDATE`, `DELETE` |
| **Hash Indexing** | O(1) lookups — **83× faster** than full table scans |
| **Schema & Type Validation** | Enforces column types at insert/update time |
| **Persistent Storage** | Data survives restarts via custom binary format |
| **HTTP Server** | C++ backend serves real HTTP — browser talks to the live engine |
| **Browser Dashboard** | Query your database from a web UI during demos |
| **CLI** | Interactive shell with history, `HELP`, and `CLEAR` |
| **Test Suite** | Automated tests at 96% coverage |
| **Benchmarks** | Performance suite measuring index vs. scan throughput |

---

## Project Structure

```
mini-db/
├── CMakeLists.txt
├── lib/
│   └── httplib.h              # Single-header HTTP library
├── include/
│   ├── lexer.h
│   ├── parser.h
│   ├── token.h
│   ├── table.h
│   ├── storage.h
│   ├── index.h
│   ├── schema.h
│   └── testrunner.h
├── src/
│   ├── main.cpp               # CLI entry point
│   ├── server_main.cpp        # HTTP server entry point
│   ├── server.cpp             # HTTP route handlers
│   ├── dashboard.html         # Browser UI (served by C++ backend)
│   ├── parser/
│   │   ├── lexer.cpp          # Tokenizer
│   │   └── parcer.cpp         # AST builder
│   ├── engine/
│   │   ├── table.cpp          # Core query execution
│   │   ├── schema.cpp         # Type validation
│   │   └── testrunner.cpp     # Automated test suite
│   ├── storage/
│   │   └── storage.cpp        # Binary persistence
│   └── index/
│       └── index.cpp          # Hash index
├── tests/
│   ├── test_insert.txt
│   ├── test_select.txt
│   ├── test_update.txt
│   ├── test_delete.txt
│   ├── test_schema.txt
│   └── test_edge.txt
└── data/
    └── database.db            # Persistent storage file
```

---

## Build & Run

### Prerequisites
- CMake ≥ 3.15
- C++17 compiler (GCC or Clang)

### Build
```bash
git clone https://github.com/yourusername/KaskiDB.git
cd KaskiDB
mkdir build && cd build
cmake ..
make
```

### Start the server
```bash
./kaskidb --server
# Open http://localhost:8080 in your browser
```

### Use the CLI
```bash
./kaskidb
> HELP
> INSERT INTO users (id, name, age) VALUES (1, "alice", 30)
> SELECT * FROM users WHERE age > 25
> UPDATE users SET age = 31 WHERE id = 1
> DELETE FROM users WHERE id = 1
```

---

## Performance

Hash indexing delivers up to a **2680× speedup** over linear table scans — benchmarked live against 100k rows.

| Operation | No Index | With Hash Index |
|---|---|---|
| Point lookup (10k rows)  | 5.76ms | 0.015ms — **383x faster** |
| Point lookup (100k rows) | 73.97ms | 0.027ms — **2680x faster** |
| Filtered SELECT | O(n) scan | O(1) hash lookup |

Benchmarks are reproducible — run `./kaskidb --bench` to see results on your machine.

---

## Project Phases

Built incrementally across 12 phases:

1. CMake project structure
2. In-memory engine
3. WHERE filtering
4. Persistent storage (custom binary format)
5. Query parser — Lexer → Tokens → AST
6. Hash indexing (83× speedup)
7. Full CRUD — DELETE + UPDATE
8. AND multi-conditions
9. Schema + type validation
10. Performance benchmarks
11. Automated test suite (96% coverage)
12. Web server — C++ HTTP backend + browser frontend

---

## Why I built this

Most developers use databases as black boxes. I wanted to understand what's actually happening inside — how data gets stored, how indexes work, how a SQL string becomes an executed query.

Building KaskiDB forced me to think about memory layout, file I/O, parser design, and HTTP — all at once. The result is a system I understand completely, every byte of it.

---

## Tech Stack

- **Language:** C++17
- **Build system:** CMake
- **HTTP:** httplib (single-header) or Crow
- **Frontend:** Vanilla HTML/CSS/JS
- **Storage:** Custom binary format (no SQLite, no external libs)

---

## License

MIT
