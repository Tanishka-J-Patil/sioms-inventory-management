#ifndef SIOMS_DOMAIN_ORDER_H
#define SIOMS_DOMAIN_ORDER_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "sioms/domain/Date.h"
#include "sioms/domain/OrderItem.h"

namespace sioms {

/** @brief Lifecycle status for supplier Purchase Orders. */
enum class PurchaseOrderStatus {
    Draft,
    Placed,
    PartiallyReceived,
    Received,
    Cancelled
};

/** @brief Lifecycle status for customer Sales Orders. */
enum class SalesOrderStatus {
    Draft,
    Confirmed,
    Completed,
    Cancelled
};

/**
 * @brief Abstract base class for PurchaseOrder and SalesOrder, owning OrderItems via composition.
 */
class Order {
public:
    /** @brief Constructs an Order with at least an ID and date. */
    Order(std::string orderId, Date createdDate, std::vector<OrderItem> items = {});

    /** @brief Virtual destructor. */
    virtual ~Order() = default;

    /** @brief Returns order kind ("PurchaseOrder" or "SalesOrder"). */
    virtual std::string getOrderType() const = 0;

    /** @brief Returns order ID. */
    const std::string& orderId() const { return orderId_; }
    /** @brief Returns order creation date. */
    const Date& createdDate() const { return createdDate_; }
    /** @brief Returns immutable list of owned OrderItems. */
    const std::vector<OrderItem>& items() const { return items_; }
    /** @brief Returns mutable reference to owned OrderItems. */
    std::vector<OrderItem>& mutableItems() { return items_; }

    /** @brief Adds an OrderItem to this order. */
    void addItem(const OrderItem& item);

    /** @brief Computes sum of item gross subtotals in paise. */
    std::int64_t grossSubtotalPaise() const;

    /** @brief Computes sum of item grand totals (after discount + GST) in paise. */
    std::int64_t totalAmountPaise() const;

protected:
    Order() = default;
    Order(const Order&) = default;
    Order& operator=(const Order&) = default;
    Order(Order&&) noexcept = default;
    Order& operator=(Order&&) noexcept = default;

private:
    std::string orderId_;
    Date createdDate_;
    std::vector<OrderItem> items_;
};

/**
 * @brief Replenishment order placed with a Supplier supporting partial receipts.
 */
class PurchaseOrder : public Order {
public:
    /** @brief Default constructor for repository containers. */
    PurchaseOrder() = default;

    /** @brief Constructs a PurchaseOrder. */
    PurchaseOrder(std::string orderId,
                  std::string supplierId,
                  Date createdDate,
                  PurchaseOrderStatus status = PurchaseOrderStatus::Draft,
                  std::vector<OrderItem> items = {},
                  std::map<std::string, int> receivedQuantities = {},
                  std::string notes = "");

    /** @brief Returns "PurchaseOrder". */
    std::string getOrderType() const override { return "PurchaseOrder"; }

    /** @brief Returns supplier ID. */
    const std::string& supplierId() const { return supplierId_; }
    /** @brief Returns current PurchaseOrderStatus. */
    PurchaseOrderStatus status() const { return status_; }
    /** @brief Returns optional notes. */
    const std::string& notes() const { return notes_; }
    /** @brief Returns map of productId -> received quantity so far. */
    const std::map<std::string, int>& receivedQuantities() const { return receivedQuantities_; }

    /** @brief Returns received quantity so far for a product. */
    int receivedForProduct(const std::string& productId) const;
    /** @brief Returns remaining unreceived quantity for a product. */
    int pendingForProduct(const std::string& productId) const;
    /** @brief Returns true if every item has received >= ordered quantity. */
    bool isFullyReceived() const;

    /** @brief Transitions status to Placed (from Draft). */
    void place();
    /** @brief Records partial or full receipt for a product and updates status. */
    void recordReceipt(const std::string& productId, int qtyReceivedNow);
    /** @brief Cancels a Draft or Placed order. */
    void cancel();

    /** @brief Converts status enum to canonical string. */
    static std::string statusToString(PurchaseOrderStatus status);
    /** @brief Parses canonical string to PurchaseOrderStatus. */
    static PurchaseOrderStatus statusFromString(const std::string& s);

private:
    std::string supplierId_;
    PurchaseOrderStatus status_ = PurchaseOrderStatus::Draft;
    std::map<std::string, int> receivedQuantities_;
    std::string notes_;
};

/**
 * @brief Customer sales order supporting atomic confirmation and cancellation.
 */
class SalesOrder : public Order {
public:
    /** @brief Default constructor for repository containers. */
    SalesOrder() = default;

    /** @brief Constructs a SalesOrder. */
    SalesOrder(std::string orderId,
               std::string customerId,
               std::string createdByUser,
               Date createdDate,
               SalesOrderStatus status = SalesOrderStatus::Draft,
               std::vector<OrderItem> items = {});

    /** @brief Returns "SalesOrder". */
    std::string getOrderType() const override { return "SalesOrder"; }

    /** @brief Returns customer ID. */
    const std::string& customerId() const { return customerId_; }
    /** @brief Returns username of creator. */
    const std::string& createdByUser() const { return createdByUser_; }
    /** @brief Returns current SalesOrderStatus. */
    SalesOrderStatus status() const { return status_; }

    /** @brief Transitions Draft -> Confirmed. */
    void markConfirmed();
    /** @brief Transitions Confirmed -> Completed. */
    void markCompleted();
    /** @brief Transitions Draft or Confirmed -> Cancelled. */
    void markCancelled();

    /** @brief Converts status enum to canonical string. */
    static std::string statusToString(SalesOrderStatus status);
    /** @brief Parses canonical string to SalesOrderStatus. */
    static SalesOrderStatus statusFromString(const std::string& s);

private:
    std::string customerId_;
    std::string createdByUser_;
    SalesOrderStatus status_ = SalesOrderStatus::Draft;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_ORDER_H
