#include "CryptoService.h"
#include <mbedtls/sha256.h>
#include <cstring>
#include <algorithm>
#include <esp_random.h>
#include "bootloader_random.h"

CryptoService::CryptoService() {}

namespace {
void fillHardwareRandomBytes(uint8_t* buf, size_t len) {
    if (!buf || len == 0) {
        return;
    }
    // Offline device (no Wi-Fi/BLE): enable internal SAR ADC entropy source
    // temporarily so esp_fill_random() produces true hardware entropy.
    bootloader_random_enable();
    esp_fill_random(buf, len);
    bootloader_random_disable();
}
} // namespace

std::vector<uint8_t> CryptoService::generateHardwareRandom(size_t size) {
    std::vector<uint8_t> randomData(size);
    fillHardwareRandomBytes(randomData.data(), randomData.size());
    return randomData;
}

void CryptoService::secureZero(void* ptr, size_t len) {
    if (ptr && len > 0) {
        mbedtls_platform_zeroize(ptr, len);
    }
}

std::string CryptoService::generateRandomString(size_t length) {
    const std::string PRINTABLE_CHARACTERS =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789"
        "!@#$&*-_=+";

    const size_t charsetSize = PRINTABLE_CHARACTERS.size();
    const uint8_t limit = static_cast<uint8_t>((256 / charsetSize) * charsetSize);

    std::string randomString;
    randomString.reserve(length);

    bootloader_random_enable();
    while (randomString.size() < length) {
        uint8_t buf[32];
        esp_fill_random(buf, sizeof(buf));
        for (size_t i = 0; i < sizeof(buf) && randomString.size() < length; ++i) {
            if (buf[i] < limit) {
                randomString += PRINTABLE_CHARACTERS[buf[i] % charsetSize];
            }
        }
        secureZero(buf, sizeof(buf));
    }
    bootloader_random_disable();

    return randomString;
}

std::vector<uint8_t> CryptoService::deriveKeyFromPassphrase(const std::string& passphrase, const std::string& salt, size_t keySize, uint32_t iterations) {
    std::vector<uint8_t> key(keySize);

    int ret = mbedtls_pkcs5_pbkdf2_hmac_ext(
        MBEDTLS_MD_SHA256,
        reinterpret_cast<const unsigned char*>(passphrase.data()), passphrase.size(),
        reinterpret_cast<const unsigned char*>(salt.data()), salt.size(),
        iterations,
        keySize,
        key.data()
    );

    if (ret != 0) {
        secureZero(key.data(), key.size());
        throw std::runtime_error("Failed to derive key using PBKDF2.");
    }

    return key;
}

bool CryptoService::encryptAES256GCM(const std::vector<uint8_t>& plaintext,
                                     const std::vector<uint8_t>& key,
                                     const std::vector<uint8_t>& nonce,
                                     const std::vector<uint8_t>& aad,
                                     std::vector<uint8_t>& ciphertext,
                                     std::vector<uint8_t>& tag) {
    if (key.size() != V2_KEY_SIZE || nonce.size() != V2_NONCE_SIZE) {
        return false;
    }

    ciphertext.resize(plaintext.size());
    tag.resize(V2_TAG_SIZE);

    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);

    int ret = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, key.data(), 256);
    if (ret == 0) {
        ret = mbedtls_gcm_crypt_and_tag(
            &gcm,
            MBEDTLS_GCM_ENCRYPT,
            plaintext.size(),
            nonce.data(), nonce.size(),
            aad.empty() ? nullptr : aad.data(), aad.size(),
            plaintext.empty() ? nullptr : plaintext.data(),
            ciphertext.empty() ? nullptr : ciphertext.data(),
            tag.size(), tag.data()
        );
    }

    mbedtls_gcm_free(&gcm);
    if (ret != 0) {
        secureZero(ciphertext.data(), ciphertext.size());
        ciphertext.clear();
        tag.clear();
        return false;
    }
    return true;
}

bool CryptoService::decryptAES256GCM(const std::vector<uint8_t>& ciphertext,
                                     const std::vector<uint8_t>& key,
                                     const std::vector<uint8_t>& nonce,
                                     const std::vector<uint8_t>& aad,
                                     const std::vector<uint8_t>& tag,
                                     std::vector<uint8_t>& plaintext) {
    if (key.size() != V2_KEY_SIZE || nonce.size() != V2_NONCE_SIZE || tag.size() != V2_TAG_SIZE) {
        return false;
    }

    plaintext.resize(ciphertext.size());

    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);

    int ret = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, key.data(), 256);
    if (ret == 0) {
        ret = mbedtls_gcm_auth_decrypt(
            &gcm,
            ciphertext.size(),
            nonce.data(), nonce.size(),
            aad.empty() ? nullptr : aad.data(), aad.size(),
            tag.data(), tag.size(),
            ciphertext.empty() ? nullptr : ciphertext.data(),
            plaintext.empty() ? nullptr : plaintext.data()
        );
    }

    mbedtls_gcm_free(&gcm);
    if (ret != 0) {
        secureZero(plaintext.data(), plaintext.size());
        plaintext.clear();
        return false;
    }
    return true;
}

std::vector<uint8_t> CryptoService::encryptAES(const std::vector<uint8_t>& data, const std::vector<uint8_t>& key) {
    if (data.size() % 16 != 0) {
        throw std::invalid_argument("Data size must be a multiple of 16.");
    }
    if (key.size() != 16) {
        throw std::invalid_argument("Key size must be 16 bytes for AES-128.");
    }

    mbedtls_aes_context aes;
    mbedtls_aes_init(&aes);
    mbedtls_aes_setkey_enc(&aes, key.data(), 128);

    std::vector<uint8_t> encrypted(data.size());
    for (size_t i = 0; i < data.size(); i += 16) {
        mbedtls_aes_crypt_ecb(&aes, MBEDTLS_AES_ENCRYPT, data.data() + i, encrypted.data() + i);
    }

    mbedtls_aes_free(&aes);

    return encrypted;
}

std::vector<uint8_t> CryptoService::decryptAES(const std::vector<uint8_t>& encrypted, const std::vector<uint8_t>& key) {
    if (encrypted.size() % 16 != 0) {
        throw std::invalid_argument("Encrypted data size must be a multiple of 16.");
    }
    if (key.size() != 16) {
        throw std::invalid_argument("Key size must be 16 bytes for AES-128.");
    }

    mbedtls_aes_context aes;
    mbedtls_aes_init(&aes);
    mbedtls_aes_setkey_dec(&aes, key.data(), 128);

    std::vector<uint8_t> decrypted(encrypted.size());
    for (size_t i = 0; i < encrypted.size(); i += 16) {
        mbedtls_aes_crypt_ecb(&aes, MBEDTLS_AES_DECRYPT, encrypted.data() + i, decrypted.data() + i);
    }

    mbedtls_aes_free(&aes);

    return decrypted;
}

std::vector<uint8_t> CryptoService::encryptWithPassphrase(const std::string& data, const std::string& passphrase, const std::vector<uint8_t>& salt) {
    std::string saltStr(salt.begin(), salt.end());
    auto key = deriveKeyFromPassphrase(passphrase, saltStr, 16);

    size_t dataLen = data.size();
    size_t padding = 16 - (dataLen % 16);
    size_t totalLen = dataLen + padding;

    // Allocate final vector directly to avoid multiple copies in RAM
    std::vector<uint8_t> encrypted(totalLen);
    std::memcpy(encrypted.data(), data.data(), dataLen);
    std::memset(encrypted.data() + dataLen, static_cast<uint8_t>(padding), padding);

    // Encrypt in-place using mbedtls
    mbedtls_aes_context aes;
    mbedtls_aes_init(&aes);
    mbedtls_aes_setkey_enc(&aes, key.data(), 128);

    for (size_t i = 0; i < totalLen; i += 16) {
        mbedtls_aes_crypt_ecb(&aes, MBEDTLS_AES_ENCRYPT, encrypted.data() + i, encrypted.data() + i);
    }
    mbedtls_aes_free(&aes);

    return encrypted;
}

std::string CryptoService::decryptWithPassphrase(const std::vector<uint8_t>& encryptedData, const std::string& passphrase, const std::vector<uint8_t>& salt) {
    if (encryptedData.empty() || encryptedData.size() % 16 != 0) {
        return "";
    }

    std::string saltStr(salt.begin(), salt.end());
    auto key = deriveKeyFromPassphrase(passphrase, saltStr, 16);

    // Decrypt directly into string buffer to avoid extra std::vector copies
    std::string decrypted;
    decrypted.resize(encryptedData.size());

    mbedtls_aes_context aes;
    mbedtls_aes_init(&aes);
    mbedtls_aes_setkey_dec(&aes, key.data(), 128);

    for (size_t i = 0; i < encryptedData.size(); i += 16) {
        mbedtls_aes_crypt_ecb(&aes, MBEDTLS_AES_DECRYPT, encryptedData.data() + i, reinterpret_cast<uint8_t*>(&decrypted[0]) + i);
    }
    mbedtls_aes_free(&aes);

    // Supprimer le padding
    if (decrypted.empty()) {
        return "";
    }
    uint8_t padding = decrypted.back();

    // Verif du padding
    if (padding == 0 || padding > 16 || padding > decrypted.size()) {
        return ""; 
    }

    for (size_t i = decrypted.size() - padding; i < decrypted.size(); i++) {
        if (decrypted[i] != static_cast<char>(padding)) {
            return ""; // Invalid PKCS7 padding
        }
    }

    decrypted.resize(decrypted.size() - padding);
    return decrypted;
}

std::vector<uint8_t> CryptoService::generateSalt(size_t saltSize) {
    std::vector<uint8_t> salt(saltSize);
    fillHardwareRandomBytes(salt.data(), salt.size());
    return salt;
}

std::vector<uint8_t> CryptoService::generateChecksum(const std::string& data, size_t size) {
    uint8_t hash[32];
    mbedtls_sha256(reinterpret_cast<const uint8_t*>(data.data()), data.size(), hash, 0); // 0 pour SHA-256

    return std::vector<uint8_t>(hash, hash + size);
}

namespace {
constexpr uint8_t PMV2_MAGIC[4] = {'P', 'M', 'V', '2'};
constexpr uint8_t PMV2_VERSION = 0x02;
constexpr size_t PMV2_SALT_SIZE = 16;
constexpr size_t PMV2_AAD_SIZE = 4 + 1 + 4 + PMV2_SALT_SIZE; // 25 bytes
constexpr size_t PMV2_HEADER_SIZE = PMV2_AAD_SIZE + CryptoService::V2_NONCE_SIZE + CryptoService::V2_TAG_SIZE; // 53 bytes
}

bool CryptoService::isVaultV2(const std::vector<uint8_t>& payload) {
    if (payload.size() < PMV2_HEADER_SIZE) {
        return false;
    }
    return std::memcmp(payload.data(), PMV2_MAGIC, sizeof(PMV2_MAGIC)) == 0 &&
           payload[4] == PMV2_VERSION;
}

bool CryptoService::encryptVaultV2(const std::string& plaintext,
                                   const std::string& passphrase,
                                   std::vector<uint8_t>& outPayload,
                                   uint32_t iterations) {
    outPayload.clear();
    if (iterations == 0) {
        iterations = DEFAULT_PBKDF2_ITERATIONS;
    }

    auto salt = generateSalt(PMV2_SALT_SIZE);
    auto nonce = generateHardwareRandom(V2_NONCE_SIZE);
    std::string saltStr(salt.begin(), salt.end());

    std::vector<uint8_t> key;
    try {
        key = deriveKeyFromPassphrase(passphrase, saltStr, V2_KEY_SIZE, iterations);
    } catch (...) {
        return false;
    }

    outPayload.resize(PMV2_HEADER_SIZE + plaintext.size());
    uint8_t* p = outPayload.data();
    std::memcpy(p, PMV2_MAGIC, sizeof(PMV2_MAGIC));
    p[4] = PMV2_VERSION;
    for (int i = 0; i < 4; ++i) {
        p[5 + i] = static_cast<uint8_t>((iterations >> (i * 8)) & 0xFF);
    }
    std::memcpy(p + 9, salt.data(), PMV2_SALT_SIZE);
    std::memcpy(p + PMV2_AAD_SIZE, nonce.data(), V2_NONCE_SIZE);

    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);
    int ret = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, key.data(), 256);
    if (ret == 0) {
        ret = mbedtls_gcm_crypt_and_tag(
            &gcm,
            MBEDTLS_GCM_ENCRYPT,
            plaintext.size(),
            p + PMV2_AAD_SIZE, V2_NONCE_SIZE,
            p, PMV2_AAD_SIZE,
            plaintext.empty() ? nullptr : reinterpret_cast<const unsigned char*>(plaintext.data()),
            plaintext.empty() ? nullptr : (p + PMV2_HEADER_SIZE),
            V2_TAG_SIZE, p + PMV2_AAD_SIZE + V2_NONCE_SIZE
        );
    }
    mbedtls_gcm_free(&gcm);
    secureZero(key.data(), key.size());
    if (ret != 0) {
        secureZero(outPayload.data(), outPayload.size());
        outPayload.clear();
        return false;
    }
    return true;
}

bool CryptoService::decryptVaultV2(const std::vector<uint8_t>& payload,
                                   const std::string& passphrase,
                                   std::string& outPlaintext) {
    outPlaintext.clear();
    if (!isVaultV2(payload)) {
        return false;
    }

    uint32_t iterations = 0;
    for (int i = 0; i < 4; ++i) {
        iterations |= (static_cast<uint32_t>(payload[5 + i]) << (i * 8));
    }
    if (iterations == 0 || iterations > 5000000) {
        return false;
    }

    const uint8_t* p = payload.data();
    std::string saltStr(reinterpret_cast<const char*>(p + 9), PMV2_SALT_SIZE);
    std::vector<uint8_t> key;
    try {
        key = deriveKeyFromPassphrase(passphrase, saltStr, V2_KEY_SIZE, iterations);
    } catch (...) {
        return false;
    }

    size_t cipherLen = payload.size() - PMV2_HEADER_SIZE;
    outPlaintext.resize(cipherLen);

    mbedtls_gcm_context gcm;
    mbedtls_gcm_init(&gcm);
    int ret = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, key.data(), 256);
    if (ret == 0) {
        ret = mbedtls_gcm_auth_decrypt(
            &gcm,
            cipherLen,
            p + PMV2_AAD_SIZE, V2_NONCE_SIZE,
            p, PMV2_AAD_SIZE,
            p + PMV2_AAD_SIZE + V2_NONCE_SIZE, V2_TAG_SIZE,
            cipherLen == 0 ? nullptr : (p + PMV2_HEADER_SIZE),
            cipherLen == 0 ? nullptr : reinterpret_cast<unsigned char*>(&outPlaintext[0])
        );
    }
    mbedtls_gcm_free(&gcm);
    secureZero(key.data(), key.size());
    if (ret != 0) {
        if (!outPlaintext.empty()) {
            secureZero(&outPlaintext[0], outPlaintext.size());
        }
        outPlaintext.clear();
        return false;
    }
    return true;
}
