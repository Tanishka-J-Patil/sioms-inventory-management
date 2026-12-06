#ifndef SIOMS_DOMAIN_PRODUCT_H
#define SIOMS_DOMAIN_PRODUCT_H

#include <cstdint>
#include <iosfwd>
#include <memory>
#include <string>

#include "sioms/domain/Date.h"

namespace sioms {

/**
 * @brief Strongly typed product identifier wrapper used to overload find(ProductId) vs find(name).
 */
struct ProductId {
    /** @brief Raw product ID string (e.g., "P1001"). */
    std::string value;

    /** @brief Constructs a ProductId from string. */
    explicit ProductId(std::string v) : value(std::move(v)) {}
};

/**
 * @brief Abstract base entity representing any sellable inventory item.
 */
class Product {
public:
    /**
     * @brief Constructs a Product with validated invariants.
     * @throws InvalidQuantityException if prices, quantity, or minStock are negative or ID/name empty.
     */
    Product(std::string id,
            std::string name,
            std::string category,
            std::int64_t purchasePricePaise,
            std::int64_t sellingPricePaise,
            int quantity,
            int minStockLevel,
            bool active = true);

    /** @brief Virtual destructor for polymorphic deletion. */
    virtual ~Product() = default;

    /** @brief Returns the polymorphic type tag ("Electronic", "Perishable", or "General"). */
    virtual std::string getType() const = 0;

    /** @brief Returns a human-readable type-specific description. */
    virtual std::string describe() const = 0;

    /** @brief Checks whether the product is sellable on the given date. */
    virtual bool isSellable(const Date& today) const = 0;

    /** @brief Creates a deep polymorphic copy of this product. */
    virtual std::unique_ptr<Product> clone() const = 0;

    /** @brief Returns unique product ID. */
    const std::string& id() const { return id_; }
    /** @brief Returns product display name. */
    const std::string& name() const { return name_; }
    /** @brief Returns product category. */
    const std::string& category() const { return category_; }
    /** @brief Returns unit purchase price in paise. */
    std::int64_t purchasePricePaise() const { return purchasePricePaise_; }
    /** @brief Returns unit selling price in paise. */
    std::int64_t sellingPricePaise() const { return sellingPricePaise_; }
    /** @brief Returns current on-hand quantity. */
    int quantity() const { return quantity_; }
    /** @brief Returns minimum stock threshold. */
    int minStockLevel() const { return minStockLevel_; }
    /** @brief Returns whether product is active. */
    bool isActive() const { return active_; }

    /** @brief Updates product name (must be non-empty). */
    void setName(const std::string& name);
    /** @brief Updates product category (must be non-empty). */
    void setCategory(const std::string& category);
    /** @brief Updates purchase price in paise (must be >= 0). */
    void setPurchasePricePaise(std::int64_t paise);
    /** @brief Updates selling price in paise (must be >= 0). */
    void setSellingPricePaise(std::int64_t paise);
    /** @brief Sets absolute stock quantity (must be >= 0). */
    void setQuantity(int quantity);
    /** @brief Adds positive delta to stock quantity. */
    void addStock(int delta);
    /** @brief Deducts positive delta from stock; throws InsufficientStockException if > quantity. */
    void deductStock(int delta);
    /** @brief Updates minimum stock threshold (must be >= 0). */
    void setMinStockLevel(int minStock);
    /** @brief Marks product inactive (soft delete). */
    void deactivate() { active_ = false; }
    /** @brief Marks product active. */
    void activate() { active_ = true; }

    /** @brief Compares products by selling price (strict less-than). */
    bool operator<(const Product& other) const;
    /** @brief Compares products by selling price equality. */
    bool operator==(const Product& other) const;

protected:
    Product(const Product&) = default;
    Product& operator=(const Product&) = default;
    Product(Product&&) noexcept = default;
    Product& operator=(Product&&) noexcept = default;

private:
    std::string id_;
    std::string name_;
    std::string category_;
    std::int64_t purchasePricePaise_;
    std::int64_t sellingPricePaise_;
    int quantity_;
    int minStockLevel_;
    bool active_;
};

/**
 * @brief Electronic product carrying manufacturer warranty duration in months.
 */
class ElectronicProduct : public Product {
public:
    /** @brief Constructs an ElectronicProduct with warrantyMonths >= 0. */
    ElectronicProduct(std::string id,
                      std::string name,
                      std::string category,
                      std::int64_t purchasePricePaise,
                      std::int64_t sellingPricePaise,
                      int quantity,
                      int minStockLevel,
                      int warrantyMonths,
                      bool active = true);

    /** @brief Returns "Electronic". */
    std::string getType() const override;
    /** @brief Returns description including warranty months. */
    std::string describe() const override;
    /** @brief Sellable if active and quantity > 0. */
    bool isSellable(const Date& today) const override;
    /** @brief Clones this ElectronicProduct. */
    std::unique_ptr<Product> clone() const override;

    /** @brief Returns warranty period in months. */
    int warrantyMonths() const { return warrantyMonths_; }
    /** @brief Updates warranty period in months (must be >= 0). */
    void setWarrantyMonths(int months);

private:
    int warrantyMonths_;
};

/**
 * @brief Perishable product managed with expiry-tracked batches (FEFO).
 */
class PerishableProduct : public Product {
public:
    /** @brief Constructs a PerishableProduct with defaultShelfLifeDays >= 1. */
    PerishableProduct(std::string id,
                      std::string name,
                      std::string category,
                      std::int64_t purchasePricePaise,
                      std::int64_t sellingPricePaise,
                      int quantity,
                      int minStockLevel,
                      int defaultShelfLifeDays,
                      bool active = true);

    /** @brief Returns "Perishable". */
    std::string getType() const override;
    /** @brief Returns description including default shelf life. */
    std::string describe() const override;
    /** @brief Sellable if active and quantity > 0 (batch expiry checked in InventoryService). */
    bool isSellable(const Date& today) const override;
    /** @brief Clones this PerishableProduct. */
    std::unique_ptr<Product> clone() const override;

    /** @brief Returns default shelf life in days. */
    int defaultShelfLifeDays() const { return defaultShelfLifeDays_; }
    /** @brief Updates default shelf life in days (must be >= 1). */
    void setDefaultShelfLifeDays(int days);

private:
    int defaultShelfLifeDays_;
};

/**
 * @brief Standard non-perishable, non-warranty general merchandise product.
 */
class GeneralProduct : public Product {
public:
    /** @brief Constructs a GeneralProduct. */
    GeneralProduct(std::string id,
                   std::string name,
                   std::string category,
                   std::int64_t purchasePricePaise,
                   std::int64_t sellingPricePaise,
                   int quantity,
                   int minStockLevel,
                   bool active = true);

    /** @brief Returns "General". */
    std::string getType() const override;
    /** @brief Returns general merchandise description. */
    std::string describe() const override;
    /** @brief Sellable if active and quantity > 0. */
    bool isSellable(const Date& today) const override;
    /** @brief Clones this GeneralProduct. */
    std::unique_ptr<Product> clone() const override;
};

/**
 * @brief Prints formatted product summary to output stream.
 */
std::ostream& operator<<(std::ostream& os, const Product& product);

}  // namespace sioms

#endif  // SIOMS_DOMAIN_PRODUCT_H
