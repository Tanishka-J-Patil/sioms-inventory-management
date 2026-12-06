#ifndef SIOMS_UTIL_SHA256_H
#define SIOMS_UTIL_SHA256_H

#include <string>

namespace sioms {

/**
 * @brief Self-contained SHA-256 and salted password hashing utility (educational R13).
 * @note Production deployments should use bcrypt or Argon2 instead of single-pass SHA-256.
 */
class Sha256 {
public:
    /** @brief Computes lowercase 64-character hex SHA-256 digest of input bytes. */
    static std::string hashHex(const std::string& input);

    /** @brief Generates a random hex salt of the specified byte length. */
    static std::string generateSalt(std::size_t bytes = 16);

    /** @brief Computes salted SHA-256 digest for (salt + ":" + password). */
    static std::string hashPassword(const std::string& salt, const std::string& password);
};

}  // namespace sioms

#endif  // SIOMS_UTIL_SHA256_H
