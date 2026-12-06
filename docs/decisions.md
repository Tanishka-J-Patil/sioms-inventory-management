# SIOMS Architectural & Engineering Decisions

## D1: Compiler & Toolchain Selection on Windows
- **Decision**: Support MinGW-w64 (`g++` 16.2.0 WinLibs UCRT + Ninja) as the primary verified toolchain in `CMakePresets.json` (`mingw-debug`, `mingw-release`, `mingw-coverage`). Include `msvc-debug` / `msvc-release` presets marked as untested.
- **Reason**: An older `C:\MinGW\bin\g++.exe` on the system PATH failed with `{Illegal System DLL Relocation}`; `CMakePresets.json` and `scripts/*.ps1` prepend the WinLibs `mingw64/bin` directory so builds resolve cleanly without modifying system-wide PATH.

## D2: Monetary Precision & Formatting (`int64_t` Paise)
- **Decision**: All monetary values are stored in `int64_t` paise (`1 Rs = 100 paise`). Formatting outputs `"Rs. 1,234.50"` (standard thousands comma grouping with 2 decimal digits).
- **Reason**: Eliminates IEEE-754 floating-point drift across taxes, discounts, COGS, and partial payments.

## D3: Tax & Discount Rounding Rule
- **Decision**: Line discount and GST use basis points (`100 bps = 1%`, e.g., `1800 bps = 18%` GST). For each line item:
  1. `lineGross = unitPricePaise * quantity`
  2. `lineDiscount = (lineGross * discountBps + 5000) / 10000` (half-up integer rounding)
  3. `lineNet = lineGross - lineDiscount`
  4. `lineGst = (lineNet * gstBps + 5000) / 10000` (half-up integer rounding)
  5. `lineTotal = lineNet + lineGst`
- **Reason**: Deterministic per-line half-up integer rounding ensures invoice line totals always sum identically to the invoice grand total.

## D4: COGS Accounting for Gross Profit (R12)
- **Decision**: When stock is received via Purchase Orders (or seeded batches), each `Batch` records `unitCostPaise`. When a `SalesOrder` is confirmed, FEFO/FIFO batch deduction records the exact weighted average unit cost of the consumed units into `OrderItem::cogsUnitCostPaise`. Gross profit = `sum(lineNetRevenue) - sum(quantity * cogsUnitCostPaise)`.
- **Reason**: Handles mixed purchase costs over time accurately rather than using a naive `totalSales - totalPurchases` or current product price.

## D5: Cancel Idempotency vs Double-Cancel Guard (R6)
- **Decision**: Cancelling a `Confirmed` sales order restores stock once and sets status to `Cancelled`. Calling `cancelOrder` a second time throws `InvalidOrderStateException` and makes zero inventory mutations.
- **Reason**: Enforces strict state-machine integrity while guaranteeing stock can never be double-restored.

## D6: CSV Schema & Escaping
- **Decision**: Each CSV starts with `# schema_version=1` on line 1, followed by column headers on line 2. Fields containing `,`, `"`, `\r`, or `\n` are wrapped in double quotes with internal `"` doubled (`""`). Saves write to `<path>.tmp` and atomically replace via `std::filesystem::rename`.

## D7: Smart Alert Threshold Boundaries
- **Decision**:
  - `OutOfStock`: `quantity == 0`
  - `LowStock`: `0 < quantity <= minStockLevel` (triggers at and below `minStockLevel`; `minStockLevel + 1` is normal)
  - `Expired`: `expiryDate < today` (daysUntil < 0)
  - `ExpiringSoon`: `0 <= today.daysUntil(expiryDate) <= expiryWarningDays` (triggers on `today` up to and including `N` days ahead; `N + 1` does not trigger)
  - `UnusuallyHighStock`: `minStockLevel > 0 && quantity > minStockLevel * highStockMultiplier` (strictly above the multiple; equal to `minStockLevel * multiplier` does not trigger)
  - Replenishment suggestion: `max(0, targetStock - currentStock)` where default `targetStock = minStockLevel * 2`.

## D8: Web API Exception-to-HTTP Status Mapping
- **Decision**: Map existing custom domain exceptions at the `ApiController` boundary as follows:
  - `InvalidQuantityException` / malformed JSON -> `400 Bad Request`
  - `AuthenticationException` / missing or expired Bearer token -> `401 Unauthorized`
  - `PermissionDeniedException` / forced first-login password change gate -> `403 Forbidden`
  - Missing resource ID (`findById` returns `std::nullopt`) -> `404 Not Found`
  - `DuplicateIdException`, `InvalidOrderStateException`, `InsufficientStockException`, `ExpiredProductException` -> `409 Conflict`
  - `StorageException` / unexpected error -> `500 Internal Server Error`

## D9: Web Session Management Without Modifying Services
- **Decision**: Rather than modifying `AuthService` (frozen per constraint), `WebSessionManager` creates one authenticated `AuthService` instance per Bearer token (`std::shared_ptr<AuthService>`) and binds the active request's `AuthService` to a `WebPermissionContext : public IPermissionChecker` under the global API mutex. This preserves salted SHA-256 verification, role checks, and `mustChangePassword` tracking with zero changes to domain, service, or repository code.

## D10: Web Concurrency Synchronization
- **Decision**: Wrap all service/repository invocations inside `ApiController` with a single `std::mutex` so concurrent `cpp-httplib` worker threads cannot interleave in-memory stock mutations or atomic CSV file renames.

## D11: Web UI Stack & Monetary Representation
- **Decision**: Serve static plain HTML/CSS/ES6 JS from `web/` (Chart.js via CDN for the dashboard sales chart) with zero Node/bundler dependencies. API payloads exchange exact `int64_t` paise fields (e.g. `sellingPricePaise`, `totalPaise`) alongside formatted `"Rs. ..."` display strings so the web client never introduces floating-point money drift.


