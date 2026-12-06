# SIOMS Requirements Specification

## 1. Functional Requirements (FR)

### Product Management
- **FR-01**: Register products (`Electronic`, `Perishable`, `General`) with unique ID (`P1001`), name, category, purchase price (paise), selling price (paise), quantity, minimum stock level, and status (`Active`/`Inactive`).
- **FR-02**: Update product details, deactivate products (soft delete when referenced by any transaction), search by ID or name, filter by category, sort by price or quantity, and list all products.

### Supplier Management
- **FR-03**: Register and update suppliers with ID (`S1001`), company name, contact person, phone, email, address, and supplied product IDs.
- **FR-04**: Search suppliers by ID or company/contact name and view supplier purchase order history.

### Inventory & Batch Management
- **FR-05**: View current stock levels, low-stock items, and out-of-stock items.
- **FR-06**: Record stock additions on purchase receipt, deductions on sales confirmation, and manual damaged/returned adjustments with full audit trail in `StockMovement`.
- **FR-07**: Track `PerishableProduct` inventory in `Batch` records with expiry dates and deduct stock using First-Expiry-First-Out (FEFO) order.

### Purchase Orders
- **FR-08**: Create purchase orders for a supplier with multiple items (`Draft` -> `Placed` -> `PartiallyReceived` -> `Received` or `Cancelled`).
- **FR-09**: Support partial deliveries; update inventory only for units actually received and prevent double-receipt or illegal state transitions.

### Sales Orders
- **FR-10**: Create customer sales orders (`Draft` -> `Confirmed` -> `Completed` or `Cancelled`) with multiple items.
- **FR-11**: Validate available stock and expiry before confirmation; deduct stock atomically and exactly once on `Confirm`; restore stock atomically and exactly once on `Cancel` of a `Confirmed` order.

### Billing & Invoices
- **FR-12**: Generate formatted 48-column console invoices (`INV-YYYYMMDD-0001`) idempotently per sales order (generating twice returns the existing invoice).
- **FR-13**: Calculate line discounts and configurable educational GST per line, track `Unpaid`/`Partial`/`Paid` status, and accept payments via `IPaymentMethod` (`Cash`, `UPI`, `Card`), rejecting overpayment.

### Customer Management
- **FR-14**: Register, update, and search customers (`C1001`) and view their purchase history.

### Smart Stock Alerts (Rule-Based)
- **FR-15**: Detect low-stock, out-of-stock, expiring-within-N-days, expired, and unusually high-stock products (above configurable multiple of minimum stock).
- **FR-16**: Compute replenishment suggestions (`target_stock - current_stock`).

### Reports & Analytics
- **FR-17**: Generate daily sales, monthly sales, purchase reports, current inventory valuation at purchase cost, low-stock reports, best-selling/slow-moving products, revenue, and COGS-based gross profit.

### Users, Roles & Audit
- **FR-18**: Authenticate users with salted SHA-256 password hashes; enforce first-login password change for the seeded `admin` account.
- **FR-19**: Enforce Role-Based Access Control (`Administrator` vs `SalesOperator`) at every service entry point and record actions in an append-only audit log.

---

## 2. Non-Functional Requirements (NFR)
- **NFR-01**: Written in portable C++17 (`std::filesystem`), verified on Windows 10/11 with MinGW-w64 (`g++`) and CMake >= 3.20.
- **NFR-02**: Integer-only monetary arithmetic (`int64_t` paise) — zero floating-point rounding drift.
- **NFR-03**: Strict 4-layer architecture (UI -> Service -> Domain; Service -> `IRepository<T>`).
- **NFR-04**: Atomic CSV saves (write temporary file + rename), RFC-4180 escaping, `schema_version` headers, and resilient skipping of corrupt CSV rows with logged warnings.
- **NFR-05**: Console UI resilient to malformed input, empty lines, integer overflow, and EOF/`Ctrl+Z`.
- **NFR-06**: >= 85% line coverage target on domain and service layers via `gcov`/`gcovr`, 0 compiler warnings on `-Wall -Wextra -Wpedantic`.

---

## 3. Assumptions & Out of Scope
### Assumptions
- Single-instance local console execution (no concurrent multi-process file locking).
- Currency is Indian Rupees (`Rs.`), stored internally in integer paise (`1 Rs = 100 paise`).
- System date defaults to local OS clock (`Date::today()`), injectable in tests for deterministic expiry/report testing.

### Out of Scope
- Legal GST filing compliance or statutory tax e-invoicing (educational GST demonstration only).
- Production key-stretching password hashing (`bcrypt`/`argon2`); project implements self-contained salted SHA-256 and documents this limitation.
- Networked/multi-user concurrent database server or GUI/web frontend.

---

## 4. MoSCoW Prioritization
- **Must Have**: Product/Supplier/Customer CRUD, FEFO Inventory, Purchase & Sales Orders with atomic rollback, Billing/Invoices, Auth/RBAC, Audit log, COGS Gross Profit, CSV persistence, Tests for R1–R14.
- **Should Have**: Smart Stock Alerts with replenishment suggestions, Full Reports suite, 24-bit ANSI Burgundy/Cream UI theme, Seed data + PowerShell reset/coverage scripts, Benchmarks.
- **Could Have**: Optional SQLite backend behind `IRepository<T>` (`Phase 8`).
- **Won't Have**: Web server, GUI, real payment gateway integration, legal tax filing export.
