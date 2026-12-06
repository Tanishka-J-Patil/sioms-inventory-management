# SIOMS Test Plan & Business Rule Matrix

| Rule ID | Business Rule Summary | Test File | Test Cases |
| :--- | :--- | :--- | :--- |
| **R1** | Stock can never go negative | `inventory_test.cpp` | `DeductBeyondStockThrowsInsufficientStock`, `DamagedBeyondStockRejected` |
| **R2** | Duplicate product/supplier/customer/user IDs rejected | `product_supplier_test.cpp`, `order_test.cpp`, `auth_report_test.cpp` | `DuplicateProductIdThrows`, `DuplicateSupplierIdThrows`, `DuplicateCustomerIdThrows`, `DuplicateUserIdThrows` |
| **R3** | Zero/negative quantities and negative prices rejected | `product_supplier_test.cpp`, `order_test.cpp` | `NegativePriceThrows`, `ZeroOrNegativeQuantityThrows` |
| **R4** | Selling more than available stock rejected | `order_test.cpp` | `ConfirmSalesOrderExceedingStockThrows` |
| **R5** | PO cannot be received twice; partial receipt adds only delta; illegal transitions throw | `order_test.cpp` | `PartialReceiveThenCompleteReceive`, `ReceiveAlreadyReceivedPoThrows`, `IllegalOrderStateTransitionThrows` |
| **R6** | Cancelling Confirmed sale restores stock once; second cancel rejected | `order_test.cpp` | `CancelConfirmedSaleRestoresStockOnceAndRejectsSecondCancel` |
| **R7** | Confirming sale deducts stock exactly once | `order_test.cpp` | `ConfirmSalesOrderDeductsStockOnceAndRejectsDoubleConfirm` |
| **R8** | Products with transaction history are deactivated, not deleted | `product_supplier_test.cpp`, `order_test.cpp` | `DeleteProductWithHistoryDeactivatesInstead` |
| **R9** | Expired perishable products cannot be sold; FEFO batch deduction | `inventory_test.cpp`, `order_test.cpp` | `FefoDeductsEarliestNonExpiredBatchFirst`, `ExpiredPerishableSaleThrowsExpiredProduct` |
| **R10** | Generating invoice twice for one order returns same invoice | `billing_test.cpp` | `GenerateInvoiceTwiceIsIdempotent` |
| **R11** | Stock + order state change is atomic (rollback on mid-confirm failure) | `order_test.cpp` | `SimulatedMidConfirmFailureRollsBackInventoryAndOrder` |
| **R12** | Gross profit uses Cost of Goods Sold (COGS) | `auth_report_test.cpp` | `GrossProfitMatchesHandCalculatedMixedBatchCogs` |
| **R13** | Passwords never stored in plaintext | `auth_report_test.cpp` | `UsersCsvNeverContainsPlaintextPassword` |
| **R14** | Overpayment on invoice rejected; partial payments allowed | `billing_test.cpp` | `PartialPaymentThenFinalPayment`, `OverpaymentThrowsInvalidQuantity` |
