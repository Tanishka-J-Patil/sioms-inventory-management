#include "sioms/domain/PaymentMethod.h"

#include <cctype>
#include <utility>

namespace sioms {

CashPayment::CashPayment(std::string receiptNote) : receiptNote_(std::move(receiptNote)) {}

bool CashPayment::validate(std::int64_t amountPaise) const {
    return amountPaise > 0;
}

UpiPayment::UpiPayment(std::string upiId, std::string txnRef)
    : upiId_(std::move(upiId)), txnRef_(std::move(txnRef)) {}

std::string UpiPayment::referenceLabel() const {
    if (txnRef_.empty()) {
        return upiId_;
    }
    return upiId_ + " (" + txnRef_ + ")";
}

bool UpiPayment::validate(std::int64_t amountPaise) const {
    if (amountPaise <= 0) {
        return false;
    }
    const auto atPos = upiId_.find('@');
    return atPos != std::string::npos && atPos > 0 && atPos + 1 < upiId_.size();
}

CardPayment::CardPayment(std::string last4Digits, std::string authCode)
    : last4Digits_(std::move(last4Digits)), authCode_(std::move(authCode)) {}

std::string CardPayment::referenceLabel() const {
    return "****" + last4Digits_ + " (" + authCode_ + ")";
}

bool CardPayment::validate(std::int64_t amountPaise) const {
    if (amountPaise <= 0 || last4Digits_.size() != 4 || authCode_.empty()) {
        return false;
    }
    for (char c : last4Digits_) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

}  // namespace sioms
