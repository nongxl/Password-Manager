#include "JsonTransformer.h"
#include <ArduinoJson.h>
#include <stdexcept>

std::string JsonTransformer::emptyJsonStructure() {
    JsonDocument doc;

    JsonObject root = doc.to<JsonObject>();
    root.createNestedArray("entries");
    root.createNestedArray("categories");

    std::string jsonContent;
    serializeJson(doc, jsonContent);

    return jsonContent;
}

std::string JsonTransformer::toJson(const std::vector<Entry>& entries) {
    JsonDocument doc;

    JsonArray entriesArray = doc.to<JsonArray>();
    for (const auto& entry : entries) {
        JsonObject entryObj = entriesArray.createNestedObject();
        entryObj["id"] = entry.getId();
        entryObj["serviceName"] = entry.getServiceName();
        entryObj["username"] = entry.getUsername();
        entryObj["email"] = entry.getEmail();
        entryObj["password"] = entry.getPassword();
        entryObj["website"] = entry.getWebsite();
        entryObj["categoryIndex"] = entry.getCategoryIndex();
        entryObj["notes"] = entry.getNotes();
        entryObj["createdAt"] = static_cast<long>(entry.getCreatedAt());
        entryObj["updatedAt"] = static_cast<long>(entry.getUpdatedAt());
        entryObj["expiresAt"] = static_cast<long>(entry.getExpiresAt());
    }

    std::string jsonContent;
    serializeJson(doc, jsonContent);
    return jsonContent;
}

std::vector<Entry> JsonTransformer::fromJsonToEntries(const std::string& jsonContent) {
    JsonDocument doc;

    // Use Zero-Copy mode to avoid duplicating the entire JSON string in JsonDocument
    DeserializationError error = deserializeJson(doc, const_cast<char*>(jsonContent.data()), jsonContent.size());
    if (error) {
        return {};
    }

    std::vector<Entry> entries;
    JsonArray entriesArray = doc["entries"].as<JsonArray>();
    if (entriesArray) {
        entries.reserve(entriesArray.size());
        for (JsonObject entryObj : entriesArray) {
            Entry entry;
            entry.setId(entryObj["id"] | "");
            entry.setServiceName(entryObj["serviceName"] | "");
            entry.setUsername(entryObj["username"] | "");
            entry.setEmail(entryObj["email"] | "");
            entry.setPassword(entryObj["password"] | "");
            entry.setWebsite(entryObj["website"] | "");
            entry.setCategoryIndex(entryObj["categoryIndex"] | 0);
            entry.setNotes(entryObj["notes"] | "");
            entry.setNotes2(entryObj["notes2"] | "");
            entry.setNotes3(entryObj["notes3"] | "");
            entry.setLink(entryObj["link"] | "");
            entry.setCreatedAt(entryObj["createdAt"] | 0);
            entry.setUpdatedAt(entryObj["updatedAt"] | 0);
            entry.setExpiresAt(entryObj["expiresAt"] | 0);

            entries.push_back(entry);
        }
    }

    return entries;
}

std::string JsonTransformer::toJson(const std::vector<Category>& categories) {
    JsonDocument doc;

    JsonArray categoriesArray = doc.to<JsonArray>();
    for (const auto& category : categories) {
        JsonObject categoryObj = categoriesArray.createNestedObject();
        categoryObj["index"] = category.getIndex();
        categoryObj["name"] = category.getName();
        categoryObj["colorCode"] = category.getColorCode();
        categoryObj["iconPath"] = category.getIconPath();
    }

    std::string jsonContent;
    serializeJson(doc, jsonContent);
    return jsonContent;
}

namespace {
void skipWs(const std::string& s, size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) {
        ++i;
    }
}

bool parseJsonString(const std::string& s, size_t& i, std::string& out) {
    skipWs(s, i);
    if (i >= s.size() || s[i] != '"') return false;
    ++i;
    out.clear();
    while (i < s.size()) {
        char c = s[i++];
        if (c == '"') return true;
        if (c == '\\' && i < s.size()) {
            char e = s[i++];
            switch (e) {
                case '"':  out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/':  out.push_back('/'); break;
                case 'b':  out.push_back('\b'); break;
                case 'f':  out.push_back('\f'); break;
                case 'n':  out.push_back('\n'); break;
                case 'r':  out.push_back('\r'); break;
                case 't':  out.push_back('\t'); break;
                default:   out.push_back(e); break;
            }
        } else {
            out.push_back(c);
        }
    }
    return false;
}

long long parseJsonInt(const std::string& s, size_t& i) {
    skipWs(s, i);
    bool neg = false;
    if (i < s.size() && s[i] == '-') {
        neg = true;
        ++i;
    }
    long long val = 0;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
        val = val * 10 + (s[i] - '0');
        ++i;
    }
    return neg ? -val : val;
}

void skipJsonValue(const std::string& s, size_t& i) {
    skipWs(s, i);
    if (i >= s.size()) return;
    if (s[i] == '"') {
        std::string tmp;
        parseJsonString(s, i, tmp);
    } else if (s[i] == '{') {
        int depth = 1; ++i;
        while (i < s.size() && depth > 0) {
            if (s[i] == '"') { std::string tmp; parseJsonString(s, i, tmp); continue; }
            if (s[i] == '{') ++depth;
            else if (s[i] == '}') --depth;
            ++i;
        }
    } else if (s[i] == '[') {
        int depth = 1; ++i;
        while (i < s.size() && depth > 0) {
            if (s[i] == '"') { std::string tmp; parseJsonString(s, i, tmp); continue; }
            if (s[i] == '[') ++depth;
            else if (s[i] == ']') --depth;
            ++i;
        }
    } else {
        while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']') ++i;
    }
}
} // namespace

bool JsonTransformer::extractEntriesAndCategoriesFromJson(const std::string& jsonContent, std::vector<Entry>& outEntries, std::vector<Category>& outCategories) {
    outEntries.clear();
    outCategories.clear();

    size_t i = 0;
    skipWs(jsonContent, i);
    if (i >= jsonContent.size() || jsonContent[i] != '{') {
        return false;
    }
    ++i;

    std::string key;
    std::string val;
    while (i < jsonContent.size()) {
        skipWs(jsonContent, i);
        if (i >= jsonContent.size() || jsonContent[i] == '}') break;
        if (jsonContent[i] == ',') { ++i; continue; }

        if (!parseJsonString(jsonContent, i, key)) return false;
        skipWs(jsonContent, i);
        if (i >= jsonContent.size() || jsonContent[i] != ':') return false;
        ++i;
        skipWs(jsonContent, i);

        if (key == "categories" && i < jsonContent.size() && jsonContent[i] == '[') {
            ++i;
            while (i < jsonContent.size()) {
                skipWs(jsonContent, i);
                if (i >= jsonContent.size() || jsonContent[i] == ']') { if (i < jsonContent.size()) ++i; break; }
                if (jsonContent[i] == ',') { ++i; continue; }
                if (jsonContent[i] != '{') { skipJsonValue(jsonContent, i); continue; }
                ++i;

                Category category;
                while (i < jsonContent.size()) {
                    skipWs(jsonContent, i);
                    if (i >= jsonContent.size() || jsonContent[i] == '}') { if (i < jsonContent.size()) ++i; break; }
                    if (jsonContent[i] == ',') { ++i; continue; }
                    std::string fkey;
                    if (!parseJsonString(jsonContent, i, fkey)) break;
                    skipWs(jsonContent, i);
                    if (i >= jsonContent.size() || jsonContent[i] != ':') break;
                    ++i;
                    skipWs(jsonContent, i);
                    if (fkey == "index") {
                        category.setIndex((int)parseJsonInt(jsonContent, i));
                    } else if (fkey == "name" && parseJsonString(jsonContent, i, val)) {
                        category.setName(val);
                    } else if (fkey == "colorCode" && parseJsonString(jsonContent, i, val)) {
                        category.setColorCode(val);
                    } else if (fkey == "iconPath" && parseJsonString(jsonContent, i, val)) {
                        category.setIconPath(val);
                    } else {
                        skipJsonValue(jsonContent, i);
                    }
                }
                outCategories.push_back(std::move(category));
            }
        } else if (key == "entries" && i < jsonContent.size() && jsonContent[i] == '[') {
            // Pre-count entry objects to reserve exact capacity and avoid 2x vector reallocation spikes
            size_t entryCount = 0;
            {
                size_t scan = i + 1;
                int depth = 0;
                bool inStr = false;
                while (scan < jsonContent.size()) {
                    char c = jsonContent[scan++];
                    if (inStr) {
                        if (c == '\\' && scan < jsonContent.size()) ++scan;
                        else if (c == '"') inStr = false;
                    } else {
                        if (c == '"') inStr = true;
                        else if (c == '{') { if (depth == 0) ++entryCount; ++depth; }
                        else if (c == '}') { if (depth > 0) --depth; }
                        else if (c == ']' && depth == 0) break;
                    }
                }
            }
            if (entryCount > 0) {
                log_e("[JSON] entryCount=%u sizeof(Entry)=%u need=%u heap=%u max=%u",
                      (unsigned int)entryCount, (unsigned int)sizeof(Entry),
                      (unsigned int)(entryCount * sizeof(Entry)),
                      (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
                try {
                    outEntries.reserve(entryCount);
                } catch (const std::bad_alloc&) {
                    // Fallback: let vector grow incrementally if one contiguous block is unavailable
                }
            }
            ++i;
            while (i < jsonContent.size()) {
                skipWs(jsonContent, i);
                if (i >= jsonContent.size() || jsonContent[i] == ']') { if (i < jsonContent.size()) ++i; break; }
                if (jsonContent[i] == ',') { ++i; continue; }
                if (jsonContent[i] != '{') { skipJsonValue(jsonContent, i); continue; }
                ++i;

                Entry entry;
                while (i < jsonContent.size()) {
                    skipWs(jsonContent, i);
                    if (i >= jsonContent.size() || jsonContent[i] == '}') { if (i < jsonContent.size()) ++i; break; }
                    if (jsonContent[i] == ',') { ++i; continue; }
                    std::string fkey;
                    if (!parseJsonString(jsonContent, i, fkey)) break;
                    skipWs(jsonContent, i);
                    if (i >= jsonContent.size() || jsonContent[i] != ':') break;
                    ++i;
                    skipWs(jsonContent, i);
                    if (fkey == "id" && parseJsonString(jsonContent, i, val)) {
                        entry.setId(val);
                    } else if (fkey == "serviceName" && parseJsonString(jsonContent, i, val)) {
                        entry.setServiceName(val);
                    } else if (fkey == "username" && parseJsonString(jsonContent, i, val)) {
                        entry.setUsername(val);
                    } else if (fkey == "email" && parseJsonString(jsonContent, i, val)) {
                        entry.setEmail(val);
                    } else if (fkey == "password" && parseJsonString(jsonContent, i, val)) {
                        entry.setPassword(val);
                    } else if (fkey == "website" && parseJsonString(jsonContent, i, val)) {
                        entry.setWebsite(val);
                    } else if (fkey == "categoryIndex") {
                        entry.setCategoryIndex((int)parseJsonInt(jsonContent, i));
                    } else if (fkey == "notes" && parseJsonString(jsonContent, i, val)) {
                        entry.setNotes(val);
                    } else if (fkey == "notes2" && parseJsonString(jsonContent, i, val)) {
                        entry.setNotes2(val);
                    } else if (fkey == "notes3" && parseJsonString(jsonContent, i, val)) {
                        entry.setNotes3(val);
                    } else if (fkey == "link" && parseJsonString(jsonContent, i, val)) {
                        entry.setLink(val);
                    } else if (fkey == "createdAt") {
                        entry.setCreatedAt((uint32_t)parseJsonInt(jsonContent, i));
                    } else if (fkey == "updatedAt") {
                        entry.setUpdatedAt((uint32_t)parseJsonInt(jsonContent, i));
                    } else if (fkey == "expiresAt") {
                        entry.setExpiresAt((uint32_t)parseJsonInt(jsonContent, i));
                    } else {
                        skipJsonValue(jsonContent, i);
                    }
                }
                outEntries.push_back(std::move(entry));
            }
        } else {
            skipJsonValue(jsonContent, i);
        }
    }

    return true;
}

namespace {
void appendJsonEscaped(std::string& out, const std::string& s) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
        }
    }
    out.push_back('"');
}

void appendKeyValStr(std::string& out, const char* key, const std::string& val, bool comma) {
    if (comma) out.push_back(',');
    out.push_back('"');
    out += key;
    out += "\":";
    appendJsonEscaped(out, val);
}

void appendKeyValInt(std::string& out, const char* key, long val, bool comma) {
    if (comma) out.push_back(',');
    out.push_back('"');
    out += key;
    out += "\":";
    char buf[24];
    snprintf(buf, sizeof(buf), "%ld", val);
    out += buf;
}
} // namespace

std::string JsonTransformer::mergeEntriesAndCategoriesToJson(std::vector<Entry>& entries, std::vector<Category>& categories) {
    log_e("[JSON] Save start: entries=%u cats=%u heap=%u max=%u",
          (unsigned int)entries.size(), (unsigned int)categories.size(),
          (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());

    // Exact pre-size calculation (pure integer math, 0 heap allocation)
    // Prevents std::string 2x reallocation spike (e.g. 32KB -> 64KB) on fragmented heap.
    auto escapedLen = [](const std::string& s) -> size_t {
        size_t n = 2; // quotes
        for (unsigned char c : s) {
            if (c == '"' || c == '\\' || c == '\b' || c == '\f' || c == '\n' || c == '\r' || c == '\t') n += 2;
            else if (c < 0x20) n += 6;
            else n += 1;
        }
        return n;
    };
    size_t exactSize = 32; // {"categories":[],"entries":[]}
    for (const auto& c : categories) {
        exactSize += 64 + escapedLen(c.getName()) + escapedLen(c.getColorCode()) + escapedLen(c.getIconPath());
    }
    for (const auto& e : entries) {
        exactSize += 220
            + escapedLen(e.getId()) + escapedLen(e.getServiceName()) + escapedLen(e.getUsername())
            + escapedLen(e.getEmail()) + escapedLen(e.getPassword()) + escapedLen(e.getWebsite())
            + escapedLen(e.getNotes()) + escapedLen(e.getNotes2()) + escapedLen(e.getNotes3())
            + escapedLen(e.getLink());
    }
    log_e("[JSON] Save exactSize~=%uB heap=%u max=%u",
          (unsigned int)exactSize, (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());

    // Zero-overhead streaming serialization (no ArduinoJson DOM pool)
    std::string jsonContent;
    if (ESP.getMaxAllocHeap() >= exactSize) {
        jsonContent.reserve(exactSize);
    }
    jsonContent += "{\"categories\":[";

    for (size_t i = 0; i < categories.size(); ++i) {
        if (i > 0) jsonContent.push_back(',');
        const auto& c = categories[i];
        jsonContent.push_back('{');
        appendKeyValInt(jsonContent, "index", c.getIndex(), false);
        appendKeyValStr(jsonContent, "name", c.getName(), true);
        appendKeyValStr(jsonContent, "colorCode", c.getColorCode(), true);
        appendKeyValStr(jsonContent, "iconPath", c.getIconPath(), true);
        jsonContent.push_back('}');
    }

    jsonContent += "],\"entries\":[";
    for (size_t i = 0; i < entries.size(); ++i) {
        if (i > 0) jsonContent.push_back(',');
        const auto& e = entries[i];
        jsonContent.push_back('{');
        appendKeyValStr(jsonContent, "id", e.getId(), false);
        appendKeyValStr(jsonContent, "serviceName", e.getServiceName(), true);
        appendKeyValStr(jsonContent, "username", e.getUsername(), true);
        appendKeyValStr(jsonContent, "email", e.getEmail(), true);
        appendKeyValStr(jsonContent, "password", e.getPassword(), true);
        appendKeyValStr(jsonContent, "website", e.getWebsite(), true);
        appendKeyValInt(jsonContent, "categoryIndex", e.getCategoryIndex(), true);
        appendKeyValStr(jsonContent, "notes", e.getNotes(), true);
        appendKeyValStr(jsonContent, "notes2", e.getNotes2(), true);
        appendKeyValStr(jsonContent, "notes3", e.getNotes3(), true);
        appendKeyValStr(jsonContent, "link", e.getLink(), true);
        appendKeyValInt(jsonContent, "createdAt", static_cast<long>(e.getCreatedAt()), true);
        appendKeyValInt(jsonContent, "updatedAt", static_cast<long>(e.getUpdatedAt()), true);
        appendKeyValInt(jsonContent, "expiresAt", static_cast<long>(e.getExpiresAt()), true);
        jsonContent.push_back('}');
    }

    jsonContent += "]}";
    log_e("[JSON] Save done: len=%uB heap=%u max=%u",
          (unsigned int)jsonContent.size(),
          (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
    return jsonContent;
}