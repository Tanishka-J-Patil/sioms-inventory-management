# SIOMS REST API Reference

Base URL: `http://localhost:8080/api`  
All authenticated endpoints require `Authorization: Bearer <token>`.  
All monetary values are transmitted in integer paise (`int64_t`) alongside formatted `"Rs. ..."` display strings.

## HTTP Status Code & Exception Mapping
| HTTP Status | Meaning | Mapped SIOMS Exceptions |
| :--- | :--- | :--- |
| `200 OK` / `201 Created` | Success | — |
| `400 Bad Request` | Input validation or JSON error | `InvalidQuantityException`, JSON parse/type error |
| `401 Unauthorized` | Missing/invalid/expired token or bad login | `AuthenticationException` |
| `403 Forbidden` | Role lacks permission or forced password change required | `PermissionDeniedException`, `mustChangePassword` gate |
| `404 Not Found` | Resource ID does not exist | `findById` == `nullopt` |
| `409 Conflict` | Business/inventory/state conflict | `DuplicateIdException`, `InvalidOrderStateException`, `InsufficientStockException`, `ExpiredProductException` |
| `500 Internal Server Error` | Persistence failure | `StorageException` |

Error responses use JSON: `{"error": "<message>", "code": "<CODE>"}`.

---

## Authentication & Session
| Method & Path | Role | Request / Query | Response |
| :--- | :--- | :--- | :--- |
| `GET /api/health` | Public | — | `{"status":"ok","service":"sioms_web"}` |
| `POST /api/login` | Public | `{"username","password"}` | `{"token","user":{...}}` |
| `POST /api/logout` | Any | — | `{"status":"logged_out"}` |
| `GET /api/me` | Any | — | `{"user":{...},"config":{...}}` |
| `POST /api/change-password` | Any | `{"oldPassword","newPassword"}` | `{"user":{...}}` |

## Products
| Method & Path | Role | Request / Query | Response |
| :--- | :--- | :--- | :--- |
| `GET /api/products` | Any | `?q=&category=&active=active\|inactive&sort=price\|quantity&dir=asc\|desc` | `{"items":[...]}` |
| `GET /api/products/:id` | Any | — | Product object (`404` if missing) |
| `POST /api/products` | Admin | `{"id","type","name","category","purchasePricePaise","sellingPricePaise","quantity","minStockLevel","warrantyMonths","shelfLifeDays"}` | `201` Created product |
| `PUT /api/products/:id` | Admin | Partial/full product fields | `200` Updated product |
| `DELETE /api/products/:id` | Admin | — | Soft-deactivates if referenced (`R8`), deletes otherwise |

## Suppliers & Customers
| Method & Path | Role | Request / Query | Response |
| :--- | :--- | :--- | :--- |
| `GET /api/suppliers` | Admin | `?q=` | `{"items":[...]}` |
| `POST /api/suppliers` | Admin | `{"id","company","contactPerson","phone","email","address","suppliedProductIds":[]}` | `201` Created supplier |
| `PUT /api/suppliers/:id` | Admin | Supplier fields | `200` Updated supplier |
| `GET /api/customers` | Any | `?q=` | `{"items":[...]}` |
| `POST /api/customers` | Any | `{"id","name","phone","email","address"}` | `201` Created customer |
| `PUT /api/customers/:id` | Any | Customer fields | `200` Updated customer |

## Inventory & Alerts
| Method & Path | Role | Request / Query | Response |
| :--- | :--- | :--- | :--- |
| `GET /api/inventory` | Any | — | `{"products":[...],"batches":[...],"lowStockCount","outOfStockCount"}` |
| `GET /api/inventory/movements` | Any | `?productId=` | `{"items":[...]}` |
| `POST /api/inventory/damaged` | Admin | `{"productId","quantity","date?","notes?"}` | `200` (`409` if exceeds stock) |
| `POST /api/inventory/returned` | Admin | `{"productId","quantity","date?","referenceId?","notes?"}` | `200` |
| `GET /api/alerts` | Any | `?date=YYYY-MM-DD` | `{"items":[...]}` |

## Purchase Orders
| Method & Path | Role | Request / Query | Response |
| :--- | :--- | :--- | :--- |
| `GET /api/purchase-orders` | Admin | — | `{"items":[...]}` |
| `GET /api/purchase-orders/:id` | Admin | — | PO object |
| `POST /api/purchase-orders` | Admin | `{"orderId","supplierId","items":[{"productId","quantity","unitPricePaise"}],"placeImmediately?"}` | `201` Created PO |
| `POST /api/purchase-orders/:id/place` | Admin | — | `200` Placed PO |
| `POST /api/purchase-orders/:id/receive` | Admin | `{"receivedDate?","items":[{"productId","quantity","expiryDate?"}]}` | `200` (`409` if already Received or illegal state) |
| `POST /api/purchase-orders/:id/cancel` | Admin | — | `200` Cancelled PO |

## Sales Orders
| Method & Path | Role | Request / Query | Response |
| :--- | :--- | :--- | :--- |
| `GET /api/sales-orders` | Any | — | All for Admin; own orders for SalesOperator |
| `GET /api/sales-orders/:id` | Any | — | SO object (`403` if Operator requests another user's order) |
| `POST /api/sales-orders` | Any | `{"orderId","customerId","items":[{"productId","quantity","discountBps?","gstBps?"}],"confirmImmediately?"}` | `201` Created SO |
| `POST /api/sales-orders/:id/confirm` | Any | `{"date?"}` | `200` Confirmed (`409` on stock/expiry/double-confirm) |
| `POST /api/sales-orders/:id/cancel` | Any | `{"date?"}` | `200` Cancelled (`409` on second cancel) |

## Billing & Invoices
| Method & Path | Role | Request / Query | Response |
| :--- | :--- | :--- | :--- |
| `GET /api/invoices` | Any | — | `{"items":[...]}` |
| `GET /api/invoices/:id` | Any | — | Invoice with customer, line items, payments & formatted text |
| `POST /api/invoices` | Any | `{"salesOrderId","issueDate?"}` | `200` Idempotent invoice (`R10`) |
| `POST /api/invoices/:id/payments` | Any | `{"amountPaise","method":"Cash\|UPI\|Card","upiId?","txnRef?","last4Digits?","authCode?"}` | `200` (`400` on overpayment `R14`) |

## Reports, Users & Audit
| Method & Path | Role | Request / Query | Response |
| :--- | :--- | :--- | :--- |
| `GET /api/reports/dashboard` | Any | `?date=YYYY-MM-DD` | KPI cards + 7-day sales trend |
| `GET /api/reports/daily` | Any | `?date=YYYY-MM-DD` | Daily sales + COGS profit (scoped to self for Operator) |
| `GET /api/reports/monthly` | Any | `?year=YYYY&month=M` | Monthly sales + COGS profit (scoped to self for Operator) |
| `GET /api/reports/purchases` | Admin | `?from=YYYY-MM-DD&to=YYYY-MM-DD` | Purchase summary |
| `GET /api/reports/inventory-valuation` | Admin | — | Total SKUs, units, cost valuation |
| `GET /api/reports/products` | Admin | `?top=5` | `bestSelling`, `slowMoving`, `lowStock` |
| `GET /api/users` | Admin | — | `{"items":[...]}` (no password hashes exposed) |
| `POST /api/users` | Admin | `{"username","role","password","mustChangePassword?"}` | `201` (`409` on duplicate) |
| `POST /api/users/:username/reset-password` | Admin | `{"newPassword","forceChangeNextLogin?"}` | `200` |
| `POST /api/users/:username/status` | Admin | `{"active":true\|false}` | `200` (`409` if deactivating self) |
| `GET /api/audit` | Admin | — | `{"items":[...]}` |
