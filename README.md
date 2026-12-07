# 📦 Smart Inventory & Order Management System (SIOMS)

**SIOMS** is a C++17 inventory, purchasing, sales and billing system for small shops, warehouses and distributors. It manages the full lifecycle of stock: registering products and suppliers, buying from suppliers, receiving goods (including partial deliveries), selling to customers, generating invoices, raising stock alerts and reporting on business performance.

It is built around **Object-Oriented design**, a **layered architecture**, strict **business rules** and a **tested, measured** codebase.

> 🎨 Theme: Deep Burgundy `#450920` · Warm Cream `#FFF1E6`

---

## 📸 Project Screenshots

| 🔐 Login | 📊 Dashboard |
|---|---|
| <img width="1527" height="765" alt="image" src="https://github.com/user-attachments/assets/07b150d1-38fa-4439-acfb-e58ee7faa736" />
| <img width="1516" height="768" alt="image" src="https://github.com/user-attachments/assets/68d2ce9f-a651-4bd4-945f-2f7c9f20c80c" />
 |

| 📦 Products & Inventory | 🧾 Invoice |
|---|---|
| <img width="1521" height="775" alt="image" src="https://github.com/user-attachments/assets/074b1a47-fbd5-4801-b9e6-9b6d068b6c97" />
 | <img width="1512" height="757" alt="image" src="https://github.com/user-attachments/assets/cfc90343-7679-432b-adef-9931fed82a5a" />
 |

| 🛒 Sales Order | 📈 Reports |
|---|---|
|<img width="1518" height="762" alt="image" src="https://github.com/user-attachments/assets/f40dff1d-08b6-4e04-b3e4-33fb2bcad25d" />
 | <img width="1500" height="742" alt="image" src="https://github.com/user-attachments/assets/fc39f18b-ca09-4917-aeb8-204b412e7e8e" />
 |

---

## 📖 Project Overview

Imagine a small electronics or grocery store. With SIOMS the owner can:

- Register products and suppliers
- Buy stock from suppliers and receive it (full or partial)
- Sell to customers with automatic stock deduction
- Generate invoices with discount and GST
- Get alerts for low stock, out of stock and expiring items
- View sales, purchase, inventory and profit reports
- Give staff limited access through roles

---

## ✨ Features

### 📦 Product & Supplier Management
- Add, update, search, filter and sort products
- Products with sales or purchase history are **deactivated, never deleted**
- Three product types: Electronic (warranty), Perishable (batches and expiry), General
- Supplier records with the products they supply and purchase history

### 🏬 Inventory Management
- Live stock levels with full **stock movement history**
- Damaged and returned stock recording
- **Stock can never go negative**
- **FEFO** (First-Expiry-First-Out) batch deduction for perishable goods

### 🛒 Purchase & Sales Orders
- Purchase order states: Draft → Placed → Partially Received → Received (or Cancelled)
- **Partial deliveries** supported; stock is added only for what actually arrived
- Sales order states: Draft → Confirmed → Completed (or Cancelled)
- Stock deducted **exactly once** on confirm, restored **exactly once** on cancel
- Atomic processing: if any step fails, everything rolls back

### 🧾 Billing & Invoices
- Invoice numbers like `INV-YYYYMMDD-0001`
- Per-line discount and configurable GST (educational feature)
- Cash, UPI and Card payments through a common interface
- Partial payments supported; overpayment rejected
- Generating an invoice twice never duplicates the sale

### 🔔 Smart Stock Alerts (rule-based)
- Low stock, out of stock, expiring soon, expired, unusually high stock
- Replenishment suggestion = target stock − current stock

### 📈 Reports & Analytics
- Daily and monthly sales, purchase report, revenue
- Inventory valuation at purchase cost
- Best-selling and slow-moving products
- **Gross profit calculated from cost of goods sold (COGS)**, not sales minus purchases

### 🔐 Users & Security
- Roles: **Administrator** and **Sales Operator**
- Salted SHA-256 password hashing, no plaintext passwords
- Forced password change for the default admin
- **Audit trail** of who changed what and when

---

## 🛠️ Tech Stack

| Area | Technology |
|---|---|
| Language | C++17 |
| Design | OOP, layered architecture, repository pattern |
| Libraries | STL, `std::filesystem` |
| Storage | CSV files (RFC-4180 escaping, atomic writes) |
| Build | CMake with presets |
| Testing | GoogleTest, gcov / gcovr |
| Version control | Git and GitHub |
| Platform | Windows (MinGW-w64 g++ verified) |

---

## 🏗️ System Architecture

```
                 ┌──────────────────────┐
                 │   UI Layer           │
                 │ Menus · Input · Theme│
                 └──────────┬───────────┘
                            │
                 ┌──────────▼───────────┐
                 │   Service Layer      │
                 │ Business rules, RBAC │
                 │ Audit, atomic commit │
                 └──────────┬───────────┘
                            │
                 ┌──────────▼───────────┐
                 │   Domain Layer       │
                 │ Product · Order ·    │
                 │ Invoice · User ...   │
                 └──────────┬───────────┘
                            │
                 ┌──────────▼───────────┐
                 │  Repository Layer    │
                 │ IRepository<T>       │
                 │ CsvRepository (now)  │
                 └──────────┬───────────┘
                            │
                      ┌─────▼─────┐
                      │ CSV files │
                      └───────────┘
```

Dependencies flow **downward only**. Services depend on repository *interfaces*, so another storage backend (for example SQLite) can be added without changing business logic.

---

## 🔄 Application Workflow

```
Login (role check)
      │
      ▼
Add Products & Suppliers
      │
      ▼
Create Purchase Order ──► Place ──► Receive (full or partial)
      │                                   │
      │                          Stock increases
      ▼                                   │
Create Sales Order ◄──────────────────────┘
      │
      ▼
Confirm (validate stock and expiry, deduct once, atomic)
      │
      ▼
Generate Invoice (idempotent) ──► Record Payment
      │
      ▼
Alerts · Reports · Audit Trail
```

---

## 🧩 Modules

| # | Module | Purpose |
|---|---|---|
| 1 | Product Management | Catalog, search, filter, sort, deactivate |
| 2 | Supplier Management | Supplier records and purchase history |
| 3 | Inventory Management | Stock, movements, damaged and returned stock |
| 4 | Purchase Orders | Buy from suppliers, partial receiving |
| 5 | Sales Orders | Sell to customers, stock validation |
| 6 | Billing & Invoices | Discount, GST, payments |
| 7 | Customer Management | Profiles and purchase history |
| 8 | Stock Alerts | Rule-based alerts and replenishment |
| 9 | Reports & Analytics | Sales, inventory, COGS profit |
| 10 | Users & Roles | Admin and Sales Operator access |

---

## 🧠 OOP Concepts Demonstrated

| Concept | Where it is used |
|---|---|
| Encapsulation | Private stock, price and password-hash fields with controlled mutators |
| Inheritance | `ElectronicProduct`, `PerishableProduct`, `GeneralProduct` extend `Product`; `PurchaseOrder`, `SalesOrder` extend `Order` |
| Runtime polymorphism | Virtual `getType()`, `describe()`, `isSellable()`, `clone()` |
| Abstraction | Abstract `Product`, `Order`, `IPaymentMethod`, `IRepository<T>` |
| Composition | An `Order` owns its `OrderItem` objects |
| Aggregation | Inventory refers to products by ID; suppliers refer to the products they supply |
| Function overloading | `find(id)` and `find(name)` |
| Operator overloading | Products compared by price (`<`, `==`); `Date` comparisons; `operator<<` |
| Constructors / destructors | Validated invariants, virtual destructors, RAII |
| Exception handling | Custom exception hierarchy caught at the UI boundary |

---

## 📏 Business Rules Enforced

| # | Rule |
|---|---|
| R1 | Stock never goes negative |
| R2 | Duplicate IDs are rejected |
| R3 | Zero or negative quantities and negative prices are rejected |
| R4 | Selling more than available stock is rejected |
| R5 | A purchase order cannot be received twice; partial receipts add only what arrived |
| R6 | Cancelling a confirmed sale restores stock exactly once |
| R7 | Confirming a sale deducts stock exactly once |
| R8 | Products with history are deactivated, not deleted |
| R9 | Expired products cannot be sold; FEFO deduction |
| R10 | Invoice generation is idempotent |
| R11 | Stock and status changes are atomic, with rollback on failure |
| R12 | Gross profit uses COGS |
| R13 | Passwords are stored only as salted hashes |
| R14 | Overpayment is rejected; partial payments are allowed |

---

## 🗄️ Data Storage (CSV)

Data lives in the `data/` folder as versioned CSV files:

`products` · `product_batches` · `suppliers` · `customers` · `purchase_orders` · `purchase_order_items` · `sales_orders` · `sales_order_items` · `stock_movements` · `invoices` · `payments` · `users` · `audit_log` · `config`

- Proper escaping for commas, quotes and newlines
- Writes go to a temporary file, then are renamed (crash-safe)
- Corrupt rows are skipped with a warning instead of crashing
- Money is stored as integer **paise**, never floating point

---

## 📂 Project Structure

```
SIOMS/
│
├── include/sioms/
│   ├── domain/        # Entities: Product, Order, Invoice, User ...
│   ├── repository/    # IRepository<T> and CSV implementations
│   ├── service/       # Business rules and services
│   ├── ui/            # Menus, input handling, theme
│   └── util/          # CSV, SHA-256, logger, helpers
│
├── src/               # Implementations and main.cpp
├── tests/             # GoogleTest suite
├── benchmarks/        # Performance and stress tests
├── data/              # CSV storage and seed data
├── scripts/           # build.ps1, test.ps1, reset-demo.ps1, coverage.ps1
├── docs/              # Requirements, UML, workflows, metrics, decisions
├── CMakeLists.txt
├── CMakePresets.json
└── README.md
```

---

## ⚙️ Installation Guide (Windows)

### 1️⃣ Requirements
- Git
- CMake (3.20 or newer) and Ninja
- MinGW-w64 g++ (for example the WinLibs build)

### 2️⃣ Clone the repository
```powershell
git clone https://github.com/Tanishka-J-Patil/sioms-inventory-management.git
cd sioms-inventory-management
```

### 3️⃣ Build
```powershell
& ".\scripts\build.ps1" -Preset "mingw-release"
```

### 4️⃣ Load demo data
```powershell
& ".\scripts\reset-demo.ps1"
```
This restores 30 products, 5 suppliers and 10 customers.

### 5️⃣ Run
```powershell
& ".\build\mingw-release\sioms.exe" "data"
```

Default login: `admin` / `admin123`. You are asked to set a new password on first login.

### 6️⃣ Run tests
```powershell
& ".\scripts\test.ps1" -Preset "mingw-release"
```

---

## 🎬 Quick Demo Flow

1. Log in as `admin` and set a new password
2. **Products** → add a product (stock 0)
3. **Purchase Orders** → create and place an order for 50 units → receive 30 (status becomes *Partially Received*)
4. **Sales Orders** → sell 5 units and confirm
5. **Billing & Invoices** → generate the invoice (GST and total shown)
6. **Reports** → view revenue, COGS and gross profit

---

## 📊 Measured Results

All figures come from real runs on the project's own benchmark and test executables (see `docs/metrics.md`).

| Category | Metric | Result |
|---|---|---|
| Tests | GoogleTest cases | **27 / 27 passing** |
| Coverage | Domain + service lines | **88.1%** (1,499 / 1,702) |
| Coverage | Domain + service functions | **96.2%** (225 / 234) |
| Quality | Compiler warnings | **0** (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion`) |
| Size | Production code | ~8,700 lines, 93 classes and structs |
| Performance | Product lookup by ID (10,000 products) | **0.317 µs avg, 0.700 µs p95** |
| Performance | Search by name | 1.357 ms |
| Performance | Sort 10,000 products by price | 2.298 ms |
| Performance | Monthly sales report (11,000 orders) | 6.594 ms |
| Performance | Full CSV save / load (10k products, 50k+ order items) | 92.994 ms / 115.609 ms |
| Correctness | 100,000 randomized operations (in-memory repositories) | **0 negative-stock states, 0 double-receipts** |

---

## ⚠️ Known Limitations

- Every order confirmation rewrites the CSV files, so batch throughput is low (about 29 confirmations per second in the benchmark). A write-ahead log or database backend would fix this.
- Only MinGW-w64 g++ was built and tested. MSVC presets exist but are untested.
- AddressSanitizer was not available on the MinGW toolchain used, so it was not run.
- GST billing is an **educational feature**, not certified accounting software.
- Password hashing uses salted SHA-256 for demonstration; a production system should use bcrypt or Argon2.

---

## 🔮 Future Improvements

- SQLite backend behind the existing `IRepository<T>` interfaces
- Write-ahead log or batched saves for higher throughput
- Web dashboard and REST API on top of the existing services
- MSVC build verification and sanitizer runs in CI

---

## 🎓 Key Concepts Implemented

- Object-Oriented Design in modern C++17
- Layered Architecture and the Repository Pattern
- RAII and smart pointers
- Atomic operations with rollback
- Role-based access control
- File persistence and CSV parsing
- Unit testing and coverage measurement
- Performance benchmarking and stress testing

---

## 🎯 Learning Outcomes

Through this project I gained practical experience with:

- Designing a multi-module application with clean separation of concerns
- Modelling real business workflows (purchasing, stock, sales, billing)
- Enforcing data integrity with exceptions and atomic updates
- Writing meaningful unit tests and measuring coverage
- Benchmarking code and reporting honest, reproducible numbers
- Using CMake, GoogleTest, Git and GitHub

---

## 👩‍💻 Author

**Tanishka Patil**
Computer Engineering student
🔗 GitHub: [Tanishka-J-Patil](https://github.com/Tanishka-J-Patil)

---

⭐ If you found this project useful, consider giving it a star.
