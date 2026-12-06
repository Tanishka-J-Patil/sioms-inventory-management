# Smart Inventory & Order Management System (SIOMS)

A portfolio-grade, console-based **C++17** application for small retail shops, warehouses, and distributors, built with strict layered OOP architecture, integer-only paise arithmetic (`int64_t`), FEFO batch expiry management, atomic order transactions, role-based access control, and versioned CSV persistence.

> **Theme Palette**: Deep Burgundy `#450920` · Warm Cream `#FFF1E6` · Cards `#FFFFFF` · Borders `#E8D5CA` · Text `#33242A` · Error `#B42318` · Success `#287A50`

---

## Key Features
- **Product & Supplier Catalog**: Polymorphic `Product` hierarchy (`ElectronicProduct`, `PerishableProduct`, `GeneralProduct`), overloaded `find`/`search` queries, sorting, soft deactivation when referenced by history (`R8`), and supplier product aggregation.
- **Inventory & FEFO Batches**: Lot-level `Batch` tracking with First-Expiry-First-Out (FEFO) deduction, `StockMovement` ledger, damaged/return adjustments, and strict non-negative stock enforcement (`R1`, `R9`).
- **Purchase & Sales Orders**: Partial delivery tracking on Purchase Orders (`Draft -> Placed -> PartiallyReceived -> Received`), atomic copy-commit-or-rollback Sales Order confirmation (`R11`), single stock deduction on confirm (`R7`), and single stock restoration on cancel (`R6`).
- **Billing & Invoices**: Idempotent invoice generation (`INV-YYYYMMDD-0001`, `R10`), `IPaymentMethod` strategy (`CashPayment`, `UpiPayment`, `CardPayment`), partial payment tracking, and overpayment rejection (`R14`).
- **Smart Stock Alerts & COGS Reports**: Rule-based out-of-stock, low-stock, expiring-soon, expired, and overstock alerts with replenishment suggestions; daily/monthly sales, inventory valuation, velocity, and COGS-based gross profit (`R12`).
- **Security & Audit Trail**: Salted SHA-256 password hashing (`R13`), forced first-login password change for default `admin`, RBAC (`Administrator` vs `SalesOperator`) enforced at every service entry point, and append-only audit logging.

> **Educational Disclaimers**:
> 1. **GST Calculation**: Line-level GST calculations are for educational demonstration only and do **not** constitute legal or statutory tax/accounting compliance.
> 2. **Password Hashing**: SIOMS implements self-contained salted SHA-256 (`Sha256`) with zero external crypto dependencies. Production deployments should use key-stretching algorithms such as **bcrypt** or **Argon2**.

---

## Architecture

Dependencies flow strictly downward:
1. **UI Layer** (`include/sioms/ui/`, `src/ui/`): 48-column framed console menus, safe input parser (`ConsoleIO`), 24-bit ANSI `Theme` (Windows VT setup isolated in `src/ui/Theme.cpp` under `#ifdef _WIN32` with plain-text fallback). Custom exceptions are caught at the UI boundary only.
2. **Service Layer** (`include/sioms/service/`, `src/service/`): `ProductService`, `SupplierService`, `CustomerService`, `InventoryService`, `PurchaseOrderService`, `SalesOrderService`, `BillingService`, `AlertService`, `ReportService`, `AuthService`, `AuditService`.
3. **Domain Layer** (`include/sioms/domain/`, `src/domain/`): Pure C++17 entities and value objects (`Date`, `Money`, `Product` hierarchy, `Order` hierarchy, `OrderItem`, `Batch`, `StockMovement`, `Supplier`, `Customer`, `Invoice`, `Payment`, `IPaymentMethod`, `User`, `AuditEntry`, `AppConfig`).
4. **Repository Layer** (`include/sioms/repository/`, `src/repository/`): Abstract `IRepository<T>` contracts with `Csv*Repository` implementations (RFC-4180 escaping, `# schema_version=1`, atomic temp-file write + rename, corrupt-row skip warnings).

---

## Windows Build, Test & Run (PowerShell)

> **Toolchain Note**: Only **MinGW-w64 (`g++` 16.2.0 + Ninja + CMake >= 3.20)** is verified. The `msvc-debug` and `msvc-release` presets in `CMakePresets.json` are included for convenience but are **untested**.

Always run commands from the project root in **PowerShell** (all scripts quote paths for spaces/OneDrive safety):

```powershell
# 1. Build (Debug or Release)
& ".\scripts\build.ps1" -Preset "mingw-debug"
& ".\scripts\build.ps1" -Preset "mingw-release"

# 2. Run all 29 GoogleTest unit & integration tests (core + Web API)
& ".\scripts\test.ps1" -Preset "mingw-debug"

# 3. Restore demo seed data (30 products, 5 suppliers, 10 customers)
& ".\scripts\reset-demo.ps1"

# 4. Run the interactive console application
& ".\build\mingw-release\sioms.exe" "data"

# 5. Build and start the Web UI server at http://localhost:8080
& ".\scripts\run-web.ps1"

# 6. Run coverage (requires Python + pip install gcovr)
& ".\scripts\coverage.ps1" -Preset "mingw-coverage"

# 7. Run core & concurrent Web API benchmarks (Release)
& ".\build\mingw-release\sioms_stress.exe"
& ".\build\mingw-release\sioms_benchmark.exe"
& ".\build\mingw-release\sioms_web_benchmark.exe"
```

### Default Login
- Username: `admin`
- Initial Password: `admin123` (first login requires setting a new password; stored as salted SHA-256 in `data/users.csv`).

---

## Web UI

SIOMS includes an embedded C++17 HTTP REST server (`sioms_web.exe` using `cpp-httplib` and `nlohmann/json`) serving a zero-bundler HTML/CSS/ES6 single-page application from `web/` against `/api/*` endpoints (synchronized by a single service mutex).

```powershell
& ".\scripts\reset-demo.ps1"
& ".\scripts\run-web.ps1"
# Open http://localhost:8080 in your browser
```

- **Role-Based Views**: `Administrator` accesses all 12 views (Dashboard, Products, Suppliers, Customers, Inventory & Movements, Purchase Orders, Sales Orders, Invoices & Payments, Stock Alerts, Reports, Users, Audit Log); `SalesOperator` sees only permitted views and own sales/reports.
- **Interactive Features**: Searchable/sortable/paginated tables, multi-item Sales Order builder with live paise totals & educational GST, printable invoices (`Print Invoice` button), and a 7-day sales & COGS profit Chart.js bar chart.
- **API Reference**: See [docs/api.md](docs/api.md).

### Screenshots
> _[Screenshot Placeholder: Dashboard — KPI Cards & 7-Day COGS Chart (`#450920` / `#FFF1E6` Theme)]_  
> _[Screenshot Placeholder: Multi-Item Sales Order Builder & Printable Invoice View]_

### Web UI Demo Script
1. Run `& ".\scripts\reset-demo.ps1"` and `& ".\scripts\run-web.ps1"`, then open `http://localhost:8080`.
2. **Login & Forced Password Change**: Sign in with `admin` / `admin123`, then set a new password (e.g., `Admin#2026`).
3. **Dashboard**: Inspect KPI cards and the 7-day sales/profit chart.
4. **Products**: Add `P2001` (`Mechanical Numpad`, Electronic, Buy `800.00`, Sell `1299.00`, Qty `0`, Min `5`, Warranty `12`).
5. **Purchase Orders**: Create & place a PO from `S1001` for `50` units of `P2001` at `800.00`, then click **Receive** and enter `30` (partial delivery -> status `PartiallyReceived`).
6. **Sales Orders**: Open **Sales Orders**, select `C1001`, add `5` units of `P2001`, observe the live payable total (`Rs. 7,664.10`), and submit with **Confirm Immediately**.
7. **Invoices & Print**: Click **Invoice** on the confirmed order (or generate it in **Invoices & Payments**), click **View / Print / Pay**, verify `Print Invoice`, and record a full/partial payment via Cash, UPI, or Card.
8. **Reports**: Open **Reports** to verify today's Net Revenue (`Rs. 6,495.00`), COGS (`Rs. 4,000.00`), and Gross Profit (`Rs. 2,495.00`).

---

## Documentation & Diagrams
- [REST API Reference](docs/api.md)
- [Requirements Specification](docs/requirements.md)
- [Class Responsibilities](docs/class-responsibilities.md)
- [Core Workflows](docs/workflows.md)
- [CSV Data Design](docs/data-design.md)
- [Test Plan & Business Rule Matrix (R1–R14)](docs/test-plan.md)
- [Architectural Decisions](docs/decisions.md)
- [Measurable Results & Metrics](docs/metrics.md)
- [UML Class Diagram (PlantUML)](docs/class-diagram.puml)

### Rendering the UML Diagram
No local PlantUML renderer (`plantuml`) was installed in this environment, so `docs/class-diagram.puml` is provided in source form. To render it to PNG on Windows when PlantUML is installed:
```powershell
plantuml "docs\class-diagram.puml"
# or using plantuml.jar with Java:
java -jar "path\to\plantuml.jar" "docs\class-diagram.puml"
```
