#include "sioms/repository/CsvPaymentRepository.h"

#include <utility>

#include "sioms/util/CsvUtils.h"
#include "sioms/util/Logger.h"

namespace sioms {

namespace {

const std::vector<std::string>& paymentHeaders() {
    static const std::vector<std::string> headers = {
        "payment_id", "invoice_id", "date", "amount_paise", "method", "reference"
    };
    return headers;
}

}  // namespace

CsvPaymentRepository::CsvPaymentRepository(std::string filePath) : filePath_(std::move(filePath)) {
    loadFromDisk();
}

std::optional<Payment> CsvPaymentRepository::findById(const std::string& id) const {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return std::nullopt;
    }
    return items_[it->second];
}

std::vector<Payment> CsvPaymentRepository::findAll() const {
    return items_;
}

void CsvPaymentRepository::save(const Payment& entity) {
    const auto it = indexById_.find(entity.paymentId());
    if (it == indexById_.end()) {
        indexById_[entity.paymentId()] = items_.size();
        items_.push_back(entity);
    } else {
        items_[it->second] = entity;
    }
    persistToDisk();
}

void CsvPaymentRepository::saveAll(const std::vector<Payment>& entities) {
    for (const auto& entity : entities) {
        const auto it = indexById_.find(entity.paymentId());
        if (it == indexById_.end()) {
            indexById_[entity.paymentId()] = items_.size();
            items_.push_back(entity);
        } else {
            items_[it->second] = entity;
        }
    }
    persistToDisk();
}

bool CsvPaymentRepository::remove(const std::string& id) {
    const auto it = indexById_.find(id);
    if (it == indexById_.end()) {
        return false;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(it->second));
    rebuildIndex();
    persistToDisk();
    return true;
}

bool CsvPaymentRepository::exists(const std::string& id) const {
    return indexById_.find(id) != indexById_.end();
}

std::size_t CsvPaymentRepository::count() const {
    return items_.size();
}

std::vector<Payment> CsvPaymentRepository::findByInvoiceId(const std::string& invoiceId) const {
    std::vector<Payment> out;
    for (const auto& p : items_) {
        if (p.invoiceId() == invoiceId) {
            out.push_back(p);
        }
    }
    return out;
}

void CsvPaymentRepository::reload() {
    loadFromDisk();
}

void CsvPaymentRepository::loadFromDisk() {
    items_.clear();
    indexById_.clear();
    const auto table = CsvUtils::readTable(filePath_, paymentHeaders().size());
    for (const auto& r : table.rows) {
        try {
            items_.emplace_back(r[0], r[1], Date::parse(r[2]), std::stoll(r[3]), r[4], r[5]);
        } catch (const std::exception& ex) {
            Logger::warn("Skipping corrupt payment row in " + filePath_ + ": " + ex.what());
        }
    }
    rebuildIndex();
}

void CsvPaymentRepository::persistToDisk() const {
    std::vector<std::vector<std::string>> rows;
    rows.reserve(items_.size());
    for (const auto& p : items_) {
        rows.push_back({
            p.paymentId(), p.invoiceId(), p.date().toString(),
            std::to_string(p.amountPaise()), p.method(), p.reference()
        });
    }
    CsvUtils::writeTableAtomic(filePath_, paymentHeaders(), rows);
}

void CsvPaymentRepository::rebuildIndex() {
    indexById_.clear();
    for (std::size_t i = 0; i < items_.size(); ++i) {
        indexById_[items_[i].paymentId()] = i;
    }
}

}  // namespace sioms
