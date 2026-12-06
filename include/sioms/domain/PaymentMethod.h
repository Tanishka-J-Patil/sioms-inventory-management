#ifndef SIOMS_DOMAIN_PAYMENT_METHOD_H
#define SIOMS_DOMAIN_PAYMENT_METHOD_H

#include <cstdint>
#include <string>

namespace sioms {

/**
 * @brief Abstract payment method strategy interface (Abstraction OOP requirement).
 */
class IPaymentMethod {
public:
    /** @brief Virtual destructor. */
    virtual ~IPaymentMethod() = default;

    /** @brief Returns canonical method name ("Cash", "UPI", or "Card"). */
    virtual std::string methodName() const = 0;

    /** @brief Returns payment reference string (e.g. UPI handle or masked card). */
    virtual std::string referenceLabel() const = 0;

    /** @brief Validates payment details and positive payment amount. */
    virtual bool validate(std::int64_t amountPaise) const = 0;
};

/** @brief Cash payment strategy. */
class CashPayment : public IPaymentMethod {
public:
    /** @brief Constructs CashPayment. */
    explicit CashPayment(std::string receiptNote = "CASH");

    /** @copydoc IPaymentMethod::methodName */
    std::string methodName() const override { return "Cash"; }
    /** @copydoc IPaymentMethod::referenceLabel */
    std::string referenceLabel() const override { return receiptNote_; }
    /** @copydoc IPaymentMethod::validate */
    bool validate(std::int64_t amountPaise) const override;

private:
    std::string receiptNote_;
};

/** @brief UPI digital payment strategy requiring a valid UPI ID containing '@'. */
class UpiPayment : public IPaymentMethod {
public:
    /** @brief Constructs UpiPayment with UPI VPA and transaction reference. */
    UpiPayment(std::string upiId, std::string txnRef = "");

    /** @copydoc IPaymentMethod::methodName */
    std::string methodName() const override { return "UPI"; }
    /** @copydoc IPaymentMethod::referenceLabel */
    std::string referenceLabel() const override;
    /** @copydoc IPaymentMethod::validate */
    bool validate(std::int64_t amountPaise) const override;

private:
    std::string upiId_;
    std::string txnRef_;
};

/** @brief Card payment strategy requiring last 4 digits and authorization code. */
class CardPayment : public IPaymentMethod {
public:
    /** @brief Constructs CardPayment with 4-digit card suffix and auth reference. */
    CardPayment(std::string last4Digits, std::string authCode);

    /** @copydoc IPaymentMethod::methodName */
    std::string methodName() const override { return "Card"; }
    /** @copydoc IPaymentMethod::referenceLabel */
    std::string referenceLabel() const override;
    /** @copydoc IPaymentMethod::validate */
    bool validate(std::int64_t amountPaise) const override;

private:
    std::string last4Digits_;
    std::string authCode_;
};

}  // namespace sioms

#endif  // SIOMS_DOMAIN_PAYMENT_METHOD_H
