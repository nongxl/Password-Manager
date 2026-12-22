#ifndef CRYPTO_SERVICE_H
#define CRYPTO_SERVICE_H

#include <string>
#include <vector>
#include <cstdint>
#include <stdexcept>
#include <mbedtls/aes.h>
#include <mbedtls/gcm.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/platform_util.h>
#include <States/GlobalState.h>

class CryptoService {
public:
    static constexpr size_t V2_KEY_SIZE = 32;
    static constexpr size_t V2_NONCE_SIZE = 12;
    static constexpr size_t V2_TAG_SIZE = 16;
    static constexpr uint32_t DEFAULT_PBKDF2_ITERATIONS = 100000;
    static constexpr uint32_t LEGACY_PBKDF2_ITERATIONS = 10000;

    CryptoService();

    // Key derivation and passphrase handling
    std::vector<uint8_t> deriveKeyFromPassphrase(const std::string& passphrase, const std::string& salt, size_t keySize, uint32_t iterations = LEGACY_PBKDF2_ITERATIONS);
    
    // Legacy AES-128-ECB encryption and decryption (v1 compatibility)
    std::vector<uint8_t> encryptAES(const std::vector<uint8_t>& data, const std::vector<uint8_t>& key);
    std::vector<uint8_t> decryptAES(const std::vector<uint8_t>& encrypted, const std::vector<uint8_t>& key);

    // AES-256-GCM authenticated encryption and decryption (v2)
    bool encryptAES256GCM(const std::vector<uint8_t>& plaintext,
                          const std::vector<uint8_t>& key,
                          const std::vector<uint8_t>& nonce,
                          const std::vector<uint8_t>& aad,
                          std::vector<uint8_t>& ciphertext,
                          std::vector<uint8_t>& tag);

    bool decryptAES256GCM(const std::vector<uint8_t>& ciphertext,
                          const std::vector<uint8_t>& key,
                          const std::vector<uint8_t>& nonce,
                          const std::vector<uint8_t>& aad,
                          const std::vector<uint8_t>& tag,
                          std::vector<uint8_t>& plaintext);

    // Legacy v1 passphrase-based encryption/decryption
    std::vector<uint8_t> encryptWithPassphrase(const std::string& data, const std::string& passphrase, const std::vector<uint8_t>& salt);
    std::string decryptWithPassphrase(const std::vector<uint8_t>& encryptedData, const std::string& passphrase, const std::vector<uint8_t>& salt);

    // Vault v2 (PMV2) envelope: magic(4) + version(1) + kdf_iters(4) + salt(16) + nonce(12) + tag(16) + ciphertext
    static bool isVaultV2(const std::vector<uint8_t>& payload);
    bool encryptVaultV2(const std::string& plaintext,
                        const std::string& passphrase,
                        std::vector<uint8_t>& outPayload,
                        uint32_t iterations = DEFAULT_PBKDF2_ITERATIONS);
    bool decryptVaultV2(const std::vector<uint8_t>& payload,
                        const std::string& passphrase,
                        std::string& outPlaintext);

    // Utility
    std::vector<uint8_t> generateChecksum(const std::string& data, size_t size);
    std::vector<uint8_t> generateSalt(size_t saltSize);
    std::vector<uint8_t> generateHardwareRandom(size_t size);
    std::string generateRandomString(size_t length);
    static void secureZero(void* ptr, size_t len);
};

#endif // CRYPTO_SERVICE_H
