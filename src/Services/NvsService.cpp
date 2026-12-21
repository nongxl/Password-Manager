#include "NvsService.h"
#include <nvs.h>
#include <nvs_flash.h>
#include <esp_err.h>

NvsService::NvsService()
    : globalState(GlobalState::getInstance()) {
    // Open nvs namespace
    bool ok = preferences.begin(globalState.getNvsNamespace().c_str(), false);
    log_e("[NVS] begin('%s')=%s has=%d len=%u heap=%u max=%u",
          globalState.getNvsNamespace().c_str(),
          ok ? "OK" : "FAIL",
          preferences.isKey(globalState.getNvsVaultData().c_str()) ? 1 : 0,
          (unsigned int)preferences.getBytesLength(globalState.getNvsVaultData().c_str()),
          (unsigned int)ESP.getFreeHeap(),
          (unsigned int)ESP.getMaxAllocHeap());
}

NvsService::~NvsService() {
    preferences.end(); // Close namespace
}

void NvsService::saveString(const std::string& key, const std::string& value) {
    preferences.putString(key.c_str(), value.c_str());
}

std::string NvsService::getString(const std::string& key, const std::string& defaultValue) {
    if (!preferences.isKey(key.c_str())) {
        return defaultValue;
    }
    return preferences.getString(key.c_str(), defaultValue.c_str()).c_str();
}

void NvsService::saveInt(const std::string& key, int value) {
    preferences.putInt(key.c_str(), value);
}

int NvsService::getInt(const std::string& key, int defaultValue) {
    return preferences.getInt(key.c_str(), defaultValue);
}

bool NvsService::saveBytes(const std::string& key, const std::vector<uint8_t>& data) {
    if (data.empty()) {
        log_e("[NVS] saveBytes(%s) skipped: empty", key.c_str());
        return false;
    }
    log_e("[NVS] saveBytes(%s, %uB) heap=%u max=%u",
          key.c_str(), (unsigned int)data.size(),
          (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
    size_t written = preferences.putBytes(key.c_str(), data.data(), data.size());
    size_t checkLen = preferences.getBytesLength(key.c_str());
    if (written != data.size()) {
        log_e("[NVS] putBytes(%s, %uB) FAIL written=%u checkLen=%u",
              key.c_str(), (unsigned int)data.size(), (unsigned int)written, (unsigned int)checkLen);
        return false;
    }
    log_e("[NVS] Saved %s (%uB) OK verifyLen=%u",
          key.c_str(), (unsigned int)data.size(), (unsigned int)checkLen);
    return true;
}

std::vector<uint8_t> NvsService::getBytes(const std::string& key) {
    size_t len = preferences.getBytesLength(key.c_str());
    log_e("[NVS] getBytes(%s): isKey=%d len=%u heap=%u max=%u",
          key.c_str(), preferences.isKey(key.c_str()) ? 1 : 0, (unsigned int)len,
          (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
    if (len == 0) {
        return {};
    }
    std::vector<uint8_t> data(len);
    size_t readLen = preferences.getBytes(key.c_str(), data.data(), len);
    if (readLen != len) {
        log_e("[NVS] getBytes(%s) FAIL read=%u expected=%u",
              key.c_str(), (unsigned int)readLen, (unsigned int)len);
        return {};
    }
    log_e("[NVS] getBytes(%s) OK (%uB)", key.c_str(), (unsigned int)readLen);
    return data;
}

bool NvsService::hasKey(const std::string& key) {
    return preferences.isKey(key.c_str());
}

void NvsService::remove(const std::string& key) {
    preferences.remove(key.c_str());
}

void NvsService::clearNamespace() {
    preferences.clear();
}
