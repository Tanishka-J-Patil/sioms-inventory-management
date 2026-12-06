#include "sioms/repository/CsvInvoiceRepository.h"

#include <utility>

#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

const std::vector<std::string>& invoiceHeaders() {
    static const std::vector<std::string> headers = {
        "invoice_id", "sales_order_id", "customer_id", "issue_date",
        "subtotal_paise", "discount_paise", "gst_paise", "total_paise",
        "paid_paise", "status"
    };
    return headers;
}

}  // namespace

CsvInvoiceRepository::CsvInvoiceRepository(std::string filePath) : filePath_(std::move(filePath)) {
    loadFromDisk();
}

std::optional<Invoice> CsvInvoiceRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<Invoice> CsvInvoiceRepository::findAll() const {
    return items_;
}

void CsvInvoiceRepository::save(const Invoice& entity) {
    const auto it = indexById_.find(entity.invoiceId());
    if (it == indexById_.end()) {
        indexById_[entity.invoiceId()] = items_.size();
        indexByOrder_[entity.salesOrderId()] = items_.size();
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
        indexByOrder_[entity.salesOrderId()] = it->second;
    }
    persistToDisk();
}

void CsvInvoiceRepository::saveAll(const std::vector<Invoice>& entities) {
    for (const auto& entity : entities) {
        const auto it = indexById_.find(entity.invoiceId());
        if (it == indexById_.end()) {
            indexById_[entity.invoiceId()] = items_.size();
            indexByOrder_[entity.salesOrderId()] = items_.size();
            items_.push_back(entity);
        } else {
            items_[it->second] = entity;
            indexByOrder_[entity.salesOrderId()] = it->second;
        }
    }
    persistToDisk();
}

bool CsvInvoiceRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndices();
    persistToDisk();
    return true;
}

bool CsvInvoiceRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvInvoiceRepository::count() const {
    return items_.size();
}

std::optional<Invoice> CsvInvoiceRepository::findBySalesOrderId(
    const std::string& salesOrderId) const {
    const auto it = indexByOrder_.find(salesOrderId);
    if (it == indexByOrder_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

void CsvInvoiceRepository::reload() {
    loadFromDisk();
}

void CsvInvoiceRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    indexByOrder_.clear();
    const auto table = CsvUtils::readTable(filePath_, invoiceHeaders().size());
    for (const auto& r : table.rows) {
        try {
            items_.emplace_back(r[0], r[1], r[2], Date::parse(r[3]), std::stoll(r[4]),
                                std::stoll(r[5]), std::stoll(r[6]), std::stoll(r[7]),
                                std::stoll(r[8]), Invoice::statusFromString(r[9]));
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt invoice row in " + filePath_ + ": " + ex.what());
        }
    }
    rebuildIndices();
}

void CsvInvoiceRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& inv : items_) {
        rows.push_back({
            inv.invoiceId(), inv.salesOrderId(), inv.customerId(), inv.issueDate().toString(),
            std::to_string(inv.subtotalPaise()), std::to_string(inv.discountPaise()),
            std::to_string(inv.gstPaise()), std::to_string(inv.totalPaise()),
            std::to_string(inv.paidPaise()), Invoice::statusToString(inv.status())
        });
    }
    CsvUtils::writeTableAtomic(filePath_, invoiceHeaders(), rows);
}

void CsvInvoiceRepository::rebuildIndices() {
    indexById_.clear();
    indexByOrder_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].invoiceId()] = i;
        indexByOrder_[items_[i].salesOrderId()] = i;
    }
}

}  // namespace sioms
