# SIOMS Measurable Results & Engineering Metrics

All metrics below were measured directly from actual builds, test runs, `gcov`/`gcovr`, and benchmark executables on Windows 11 with WinLibs MinGW-w64 `g++` 16.2.0 (`C++17`, Ninja).

## 1. Summary Metrics Table

| Category | Metric | Measured Result | Notes / Scope |
| :--- | :--- | :--- | :--- |
| **Tests** | Unit & Integration Tests | **27 / 27 passed (100%)** | GoogleTest (`ctest --output-on-failure`) |
| **Coverage** | Domain + Service Line Coverage | **88.1%** (1,499 / 1,702 lines) | `gcov` + `gcovr 8.9` (`mingw-coverage`) |
| **Coverage** | Domain + Service Function Coverage | **96.2%** (225 / 234 functions) | `gcov` + `gcovr 8.9` (`mingw-coverage`) |
| **Coverage** | Domain + Service Branch Coverage | **46.5%** (1,489 / 3,200 branches) | Includes GCC C++ exception-unwinding edges |
| **Coverage** | Overall Codebase Line Coverage | **66.3%** (2,637 / 3,979 lines) | `domain`, `service`, `repository`, `util`, `ui` |
| **Performance** | Product Lookup by ID (avg / p95) | **0.317 us / 0.700 us** | 10,000 lookups on 10,000 products (`-O3`) |
| **Performance** | Search by Name | **1.357 ms** | Average over 100 queries on 10,000 products |
| **Performance** | Sort by Price | **2.298 ms** | 10,000 products (`Product::operator<`) |
| **Performance** | Confirm 1,000 Sales Orders | **34,562.202 ms (28.933 orders/sec)** | Full atomic CSV rewrite per confirm (`-O3`) |
| **Performance** | Monthly Sales Report | **6.594 ms** | Aggregated over 11,000 orders / 52,000 units |
| **Performance** | Full CSV Save | **92.994 ms** | 10,000 products + 50,000 order items (`saveAll`) |
| **Performance** | Full CSV Load | **115.609 ms** | 10,000 products + 52,000 order items |
| **Stress Test** | 100,000 Randomized Operations | **0 negative-stock / 0 double-receipts** | `22,223.5 ms` via in-memory `IRepository<T>` (`-O3`) |
| **Quality** | Production Codebase Size | **8,687 LOC** (111 files) | `include/` (3,038) + `src/` (5,649); 10,297 total w/ tests & benchmarks |
| **Quality** | Classes & Structs | **93** | Declared across `include/sioms/` |
| **Quality** | Compiler Warnings | **0** | `-Wall -Wextra -Wpedantic -Wshadow -Wconversion` |
| **Quality** | AddressSanitizer (`-fsanitize=address`) | **Not run (unavailable)** | WinLibs MinGW-w64 lacks `libasan` (`ld.exe: cannot find -lasan`) |
| **Toolchain** | MSVC Presets (`msvc-debug`/`release`) | **Untested** | Only MinGW-w64 (`g++` 16.2.0) verified |

## 2. Resume Bullets (Measured Numbers Only)

- Engineered **Smart Inventory & Order Management System (SIOMS)** in **C++17** (**8,687 production LOC**, **93 classes/structs**, **0 compiler warnings** under `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`) using a strict 4-layer architecture (`UI -> Service -> Domain -> IRepository<T>`).
- Implemented **FEFO perishable batch tracking**, **atomic multi-item order commit/rollback**, **salted SHA-256 RBAC**, and **COGS-based gross profit reporting** with integer paise arithmetic, verified by **27/27 passing GoogleTest suites** and **88.1% line coverage** (`96.2%` function coverage) on domain and service layers via `gcov`/`gcovr`.
- Validated domain invariants across **100,000 randomized purchase/sale/cancel/adjustment operations**, achieving **0 negative-stock states** and **0 double-receipt or double-restore violations**.
- Benchmarked on **10,000 products** and **50,000+ sales order items**, achieving **0.317 us average / 0.700 us p95** product ID lookup latency, **2.298 ms** 10k-item price sorting, **6.594 ms** monthly COGS reporting, and **115.609 ms** full CSV reload.
