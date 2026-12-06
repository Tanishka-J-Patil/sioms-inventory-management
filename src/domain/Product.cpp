#include "sioms/domain/Product.h"

#include <ostream>
#include <utility>

#include "sioms/domain/Money.h"
#include "sioms/domain/SiomsExceptions.h"

namespace sioms {

Product::Product(std::string id,
                 std::string name,
                 std::string category,
                 std::int64_t purchasePricePaise,
                 std::int64_t sellingPricePaise,
                 int quantity,
                 int minStockLevel,
                 bool active)
    : id_(std::move(id)),
      name_(std::move(name)),
      category_(std::move(category)),
      purchasePricePaise_(purchasePricePaise),
      sellingPricePaise_(sellingPricePaise),
      quantity_(quantity),
      minStockLevel_(minStockLevel),
      active_(active) {
    if (id_.empty() || name_.empty() || category_.empty()) {
        throw InvalidQuantityException("Product ID, name, and category must be non-empty");
    }
    if (purchasePricePaise_ < 0 || sellingPricePaise_ < 0) {
        throw InvalidQuantityException("Product prices cannot be negative");
    }
    if (quantity_ < 0 || minStockLevel_ < 0) {
        throw InvalidQuantityException("Product quantity and min stock level cannot be negative");
    }
}

void Product::setName(const std::string& name) {
    if (name.empty()) {
        throw InvalidQuantityException("Product name cannot be empty");
    }
    name_ = name;
}

void Product::setCategory(const std::string& category) {
    if (category.empty()) {
        throw InvalidQuantityException("Product category cannot be empty");
    }
    category_ = category;
}

void Product::setPurchasePricePaise(std::int64_t paise) {
    if (paise < 0) {
        throw InvalidQuantityException("Purchase price cannot be negative");
    }
    purchasePricePaise_ = paise;
}

void Product::setSellingPricePaise(std::int64_t paise) {
    if (paise < 0) {
        throw InvalidQuantityException("Selling price cannot be negative");
    }
    sellingPricePaise_ = paise;
}

void Product::setQuantity(int quantity) {
    if (quantity < 0) {
        throw InvalidQuantityException("Stock quantity cannot be negative");
    }
    quantity_ = quantity;
}

void Product::addStock(int delta) {
    if (delta <= 0) {
        throw InvalidQuantityException("Stock addition delta must be positive");
    }
    quantity_ += delta;
}

void Product::deductStock(int delta) {
    if (delta <= 0) {
        throw InvalidQuantityException("Stock deduction delta must be positive");
    }
    if (delta > quantity_) {
        throw InsufficientStockException("Insufficient stock for product " + id_ +
                                         ": requested " + std::to_string(delta) + ", available " +
                                         std::to_string(quantity_));
    }
    quantity_ -= delta;
}

void Product::setMinStockLevel(int minStock) {
    if (minStock < 0) {
        throw InvalidQuantityException("Minimum stock level cannot be negative");
    }
    minStockLevel_ = minStock;
}

bool Product::operator<(const Product& other) const {
    return sellingPricePaise_ < other.sellingPricePaise_;
}

bool Product::operator==(const Product& other) const {
    return sellingPricePaise_ == other.sellingPricePaise_;
}

ElectronicProduct::ElectronicProduct(std::string id,
                                     std::string name,
                                     std::string category,
                                     std::int64_t purchasePricePaise,
                                     std::int64_t sellingPricePaise,
                                     int quantity,
                                     int minStockLevel,
                                     int warrantyMonths,
                                     bool active)
    : Product(std::move(id),
              std::move(name),
              std::move(category),
              purchasePricePaise,
              sellingPricePaise,
              quantity,
              minStockLevel,
              active),
      warrantyMonths_(warrantyMonths) {
    if (warrantyMonths_ < 0) {
        throw InvalidQuantityException("Warranty months cannot be negative");
    }
}

std::string ElectronicProduct::getType() const {
    return "Electronic";
}

std::string ElectronicProduct::describe() const {
    return name() + " [Electronic, Warranty: " + std::to_string(warrantyMonths_) + " mo]";
}

bool ElectronicProduct::isSellable(const Date& /*today*/) const {
    return isActive() && quantity() > 0;
}

std::unique_ptr<Product> ElectronicProduct::clone() const {
    return std::make_unique<ElectronicProduct>(*this);
}

void ElectronicProduct::setWarrantyMonths(int months) {
    if (months < 0) {
        throw InvalidQuantityException("Warranty months cannot be negative");
    }
    warrantyMonths_ = months;
}

PerishableProduct::PerishableProduct(std::string id,
                                     std::string name,
                                     std::string category,
                                     std::int64_t purchasePricePaise,
                                     std::int64_t sellingPricePaise,
                                     int quantity,
                                     int minStockLevel,
                                     int defaultShelfLifeDays,
                                     bool active)
    : Product(std::move(id),
              std::move(name),
              std::move(category),
              purchasePricePaise,
              sellingPricePaise,
              quantity,
              minStockLevel,
              active),
      defaultShelfLifeDays_(defaultShelfLifeDays) {
    if (defaultShelfLifeDays_ <= 0) {
        throw InvalidQuantityException("Shelf life days must be positive");
    }
}

std::string PerishableProduct::getType() const {
    return "Perishable";
}

std::string PerishableProduct::describe() const {
    return name() + " [Perishable, Shelf Life: " + std::to_string(defaultShelfLifeDays_) + " d]";
}

bool PerishableProduct::isSellable(const Date& /*today*/) const {
    return isActive() && quantity() > 0;
}

std::unique_ptr<Product> PerishableProduct::clone() const {
    return std::make_unique<PerishableProduct>(*this);
}

void PerishableProduct::setDefaultShelfLifeDays(int days) {
    if (days <= 0) {
        throw InvalidQuantityException("Shelf life days must be positive");
    }
    defaultShelfLifeDays_ = days;
}

GeneralProduct::GeneralProduct(std::string id,
                               std::string name,
                               std::string category,
                               std::int64_t purchasePricePaise,
                               std::int64_t sellingPricePaise,
                               int quantity,
                               int minStockLevel,
                               bool active)
    : Product(std::move(id),
              std::move(name),
              std::move(category),
              purchasePricePaise,
              sellingPricePaise,
              quantity,
              minStockLevel,
              active) {}

std::string GeneralProduct::getType() const {
    return "General";
}

std::string GeneralProduct::describe() const {
    return name() + " [General]";
}

bool GeneralProduct::isSellable(const Date& /*today*/) const {
    return isActive() && quantity() > 0;
}

std::unique_ptr<Product> GeneralProduct::clone() const {
    return std::make_unique<GeneralProduct>(*this);
}

std::ostream& operator<<(std::ostream& os, const Product& product) {
    os << product.id() << " | " << product.describe() << " | Sell: "
       << Money::format(product.sellingPricePaise()) << " | Qty: " << product.quantity();
    return os;
}

}  // namespace sioms
