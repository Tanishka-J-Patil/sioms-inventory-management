# SIOMS Class Responsibilities

## Domain Layer (`sioms::domain`)
| Class | Responsibility |
| :--- | :--- |
| `Date` | Immutable/value `YYYY-MM-DD` calendar date with strict validation, comparison operators, and day arithmetic. |
| `Money` | Static helpers and formatting for `int64_t` paise (`"Rs. 1,234.50"`), percentage/basis-point tax & discount rounding. |
| `Product` | Abstract base entity encapsulating ID, name, category, purchase/selling price (paise), stock quantity, min stock, active status; polymorphic `getType()`, `describe()`, `isSellable(Date)`, `clone()`, and `operator<`/`==` by selling price. |
| `ElectronicProduct` | Concrete `Product` storing warranty duration in months. |
| `PerishableProduct` | Concrete `Product` representing expiry-sensitive stock (batch-managed via FEFO). |
| `GeneralProduct` | Concrete `Product` for non-perishable standard goods. |
| `Batch` | Tracks lot/batch ID, product ID, expiry `Date`, remaining quantity, and unit purchase cost (paise) for FEFO & COGS. |
| `StockMovement` | Immutable ledger record of every stock change (`Receipt`, `Sale`, `SaleCancelRestore`, `Damaged`, `Returned`), timestamp, and reference ID. |
| `Supplier` | Vendor profile and aggregation of supplied product IDs. |
| `Customer` | Buyer profile used on sales orders and invoices. |
| `OrderItem` | Line item value object inside an `Order` (product ID, quantity, unit price, discount bps, GST bps, unit cost snapshot for COGS). |
| `Order` | Abstract base owning `OrderItem` objects (`composition`) and computing subtotals. |
| `PurchaseOrder` | Supplier replenishment order tracking `Draft`/`Placed`/`PartiallyReceived`/`Received`/`Cancelled` and received quantities per item. |
| `SalesOrder` | Customer order tracking `Draft`/`Confirmed`/`Completed`/`Cancelled`, creator username, and unit cost snapshots. |
| `IPaymentMethod` | Strategy interface (`CashPayment`, `UpiPayment`, `CardPayment`) validating payment details. |
| `Invoice` | Billing document (`INV-YYYYMMDD-0001`) storing subtotal, discount, GST, total payable, paid amount, and `Unpaid`/`Partial`/`Paid` status. |
| `Payment` | Individual payment transaction linked to an invoice. |
| `User` | Authenticated account storing username, role (`Administrator`/`SalesOperator`), salted SHA-256 hash, salt, and `mustChangePassword` flag. |
| `AuditEntry` | Append-only audit event recording timestamp, actor, action, target ID, and details. |
| `AppConfig` | Runtime settings (default GST bps, alert expiry window, high-stock multiplier, default discount bps, storage backend). |

## Repository Layer (`sioms::repository`)
- `IRepository<T>`: Generic persistence contract (`findById`, `findAll`, `save`, `remove`, `saveAll`, `exists`).
- `Csv*Repository`: RFC-4180 CSV persistence with `schema_version`, atomic temp-file write + rename, and corrupt row skipping with logged warning.

## Service Layer (`sioms::service`)
- `AuthService`: Authenticates users, manages salted SHA-256 passwords, enforces `mustChangePassword` and RBAC checks.
- `AuditService`: Records and queries user activity across all mutating services.
- `ProductService`: Enforces R2 (unique ID), R3 (valid prices/qty), R8 (soft deactivate if referenced), search/filter/sort.
- `SupplierService`: Manages suppliers, supplied products, and purchase history lookups.
- `CustomerService`: Manages customers and purchase history lookups.
- `InventoryService`: Enforces R1 (non-negative stock), FEFO batch deduction (R9), damaged/returned stock, and movement ledger.
- `PurchaseOrderService`: Enforces R5 (valid state transitions, partial receipt, no double-receipt) and updates inventory on receipt.
- `SalesOrderService`: Enforces R4, R6, R7, R9, R11 (atomic copy-commit-or-rollback on confirm/cancel).
- `BillingService`: Enforces R10 (idempotent invoice generation) and R14 (no overpayment, partial payment support).
- `AlertService`: Evaluates low-stock, out-of-stock, expiring, expired, and high-stock alerts + replenishment suggestions.
- `ReportService`: Computes daily/monthly sales, purchase totals, inventory valuation, top/slow sellers, and COGS gross profit (R12).

## UI Layer (`sioms::ui`)
- `Theme`: 24-bit ANSI styling (`#450920`, `#FFF1E6`, `#FFFFFF`, `#E8D5CA`, `#33242A`, `#B42318`, `#287A50`) with `#ifdef _WIN32` VT activation and plain-text fallback.
- `ConsoleIO`: Safe line-based input readers preventing crashes on invalid input, overflow, or EOF.
- `Application` & Menus: 48-column framed console navigation catching custom exceptions at the UI boundary.
