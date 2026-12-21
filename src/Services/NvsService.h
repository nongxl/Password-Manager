#ifndef NVS_SERVICE_H
#define NVS_SERVICE_H

#include <Preferences.h>
#include <string>
#include <vector>
#include <cstdint>
#include "States/GlobalState.h"

class NvsService {
public:
    NvsService();
    ~NvsService();

    // Read/write string
    void saveString(const std::string& key, const std::string& value);
    std::string getString(const std::string& key, const std::string& defaultValue = "");

    // Read/write int
    void saveInt(const std::string& key, int value);
    int getInt(const std::string& key, int defaultValue = 0);

    // Read/write binary bytes
    bool saveBytes(const std::string& key, const std::vector<uint8_t>& data);
    std::vector<uint8_t> getBytes(const std::string& key);
    bool hasKey(const std::string& key);

    // Utils
    void remove(const std::string& key);
    void clearNamespace();

private:
    Preferences preferences;
    GlobalState& globalState;
};

#endif // NVS_SERVICE_H
