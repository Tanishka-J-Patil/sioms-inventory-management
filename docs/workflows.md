# SIOMS Core Workflows

## 1. Purchase Order & Partial Receipt
1. Admin selects `Create Purchase Order`, picks supplier and product lines (`qty > 0`, `unitCost >= 0`).
2. `PurchaseOrderService` creates PO in `Draft`, then `placeOrder` transitions `Draft -> Placed` (no inventory change yet).
3. On delivery, Admin invokes `receiveStock(poId, itemReceipts, date, batchInfo)`.
4. `PurchaseOrderService` validates `status` is `Placed` or `PartiallyReceived`, verifies `receivedNow > 0` and `alreadyReceived + receivedNow <= orderedQty` (R5).
5. `InventoryService::receiveStock` increments `Product::quantity`, creates a `Batch` (with expiry for perishables or lot cost for COGS), and logs `StockMovement(Receipt)`.
6. PO transitions to `PartiallyReceived` if any item remains pending, or `Received` when all items are fully received.

## 2. Create & Confirm Sales Order (Atomic)
1. Operator/Admin creates `SalesOrder` in `Draft` with customer ID and line items.
2. `confirmOrder(orderId, today)` executes inside an atomic copy-then-commit scope (R11):
   - Validates order is `Draft` (R5).
   - Loads working copies of affected products and batches.
   - For each item: validates product is active, requested qty > 0 (R3), available stock >= qty (R4), and for `PerishableProduct`, checks non-expired batches have sufficient sum (R9).
   - Deducts `Batch` quantities in FEFO order (earliest `expiryDate` first, skipping `expiryDate < today`) and records weighted/actual unit cost on the `OrderItem` for COGS (R12).
   - Decrements `Product::quantity` (R1).
   - If any step throws (`InsufficientStockException`, `ExpiredProductException`, simulated persistence error), working copies are discarded — committed repositories remain untouched (R11).
   - On full success, commits updated products, batches, stock movements, and sets order status to `Confirmed` (R7).

## 3. Cancel Sales Order
1. `cancelOrder(orderId, today)` validates current state:
   - If `Draft`: transitions directly to `Cancelled` (no stock change).
   - If `Confirmed`: atomically restores deducted quantities back to product & batches, logs `StockMovement(SaleCancelRestore)`, and transitions to `Cancelled` (R6).
   - If already `Cancelled` or `Completed`: throws `InvalidOrderStateException` (or no-op idempotency check per service contract — throwing `InvalidOrderStateException` on second cancel guarantees no double-restore).

## 4. Invoice Generation & Payment
1. `BillingService::generateInvoice(salesOrderId, date)` checks if an invoice already exists for `salesOrderId`; if yes, returns it unchanged (R10).
2. Verifies `SalesOrder` is `Confirmed` or `Completed`.
3. Computes line net = `unitPrice * qty - lineDiscount`, line GST = round-half-up(`lineNet * gstBps / 10000`), sums payable total, assigns `INV-YYYYMMDD-NNNN`, saves invoice (`Unpaid`).
4. `recordPayment(invoiceId, amountPaise, IPaymentMethod)` validates `amountPaise > 0` and `paidPaise + amountPaise <= totalPayablePaise` (R14), validates payment method details, saves `Payment`, updates invoice status (`Partial` or `Paid`), and marks `SalesOrder` `Completed` when `Paid`.

## 5. Login & Role Check
1. User enters username & password at Login Menu.
2. `AuthService::login` hashes `salt + password` with `Sha256` and compares with stored hash (R13).
3. If `mustChangePassword == true` (seeded `admin`), UI forces password update before entering Dashboard.
4. Every service method checks `AuthService::requireRole(...)` (when session enforcement is active) and throws `PermissionDeniedException` if a `SalesOperator` attempts restricted actions (e.g., user management, supplier edits, purchase orders).
