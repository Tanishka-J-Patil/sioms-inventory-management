# SIOMS CSV Data Design

All CSV files reside in `data/`, begin with a metadata header line `# schema_version=1` followed by the RFC-4180 column header row, use atomic write (`<file>.tmp` then `std::filesystem::rename`), and skip malformed rows with a warning logged via `Logger`.

| File | Columns | Primary Key / Foreign Keys |
| :--- | :--- | :--- |
| `products.csv` | `id,type,name,category,purchase_price_paise,selling_price_paise,quantity,min_stock_level,active,warranty_months,shelf_life_days` | PK: `id` |
| `product_batches.csv` | `batch_id,product_id,received_date,expiry_date,initial_qty,remaining_qty,unit_cost_paise` | PK: `batch_id`, FK: `product_id` |
| `suppliers.csv` | `id,company,contact_person,phone,email,address,supplied_product_ids` | PK: `id` (`supplied_product_ids` semicolon-delimited) |
| `customers.csv` | `id,name,phone,email,address` | PK: `id` |
| `purchase_orders.csv` | `order_id,supplier_id,created_date,status,notes` | PK: `order_id`, FK: `supplier_id` |
| `purchase_order_items.csv` | `order_id,product_id,ordered_qty,received_qty,unit_cost_paise` | Composite PK: `(order_id, product_id)` |
| `sales_orders.csv` | `order_id,customer_id,created_by,created_date,status` | PK: `order_id`, FK: `customer_id`, `created_by` |
| `sales_order_items.csv` | `order_id,product_id,quantity,unit_price_paise,discount_bps,gst_bps,cogs_unit_cost_paise` | Composite PK: `(order_id, product_id)` |
| `stock_movements.csv` | `movement_id,product_id,batch_id,delta,reason,reference_id,date,notes` | PK: `movement_id`, FK: `product_id` |
| `invoices.csv` | `invoice_id,sales_order_id,customer_id,issue_date,subtotal_paise,discount_paise,gst_paise,total_paise,paid_paise,status` | PK: `invoice_id`, Unique FK: `sales_order_id` |
| `payments.csv` | `payment_id,invoice_id,date,amount_paise,method,reference` | PK: `payment_id`, FK: `invoice_id` |
| `users.csv` | `username,role,salt,password_hash,must_change_password,active` | PK: `username` |
| `audit_log.csv` | `entry_id,timestamp,username,action,target_id,details` | PK: `entry_id` |
| `config.csv` | `key,value` | PK: `key` (`default_gst_bps`, `alert_expiry_days`, `high_stock_multiplier`, `default_discount_bps`, `storage_backend`) |
