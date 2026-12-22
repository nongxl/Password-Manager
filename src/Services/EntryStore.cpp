#include "EntryStore.h"
#include <Services/CryptoService.h>
#include <Services/IME/IME.h>
#include <SPIFFS.h>
#include <algorithm>
#include <cstring>

namespace {
char computeSortInitial(const std::string& name);
bool lessIndexItem(const EntryStore::IndexItem& a, const EntryStore::IndexItem& b);

void appendLenPrefixedStr(std::vector<uint8_t>& buf, const std::string& s) {
    uint16_t len = static_cast<uint16_t>(s.size() > 65535 ? 65535 : s.size());
    const uint8_t* lp = reinterpret_cast<const uint8_t*>(&len);
    buf.insert(buf.end(), lp, lp + sizeof(len));
    if (len > 0) {
        const uint8_t* sp = reinterpret_cast<const uint8_t*>(s.data());
        buf.insert(buf.end(), sp, sp + len);
    }
}

void appendU32(std::vector<uint8_t>& buf, uint32_t v) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
    buf.insert(buf.end(), p, p + sizeof(v));
}

bool readLenPrefixedStrFromBuf(const std::vector<uint8_t>& buf, size_t& off, std::string& out) {
    uint16_t len = 0;
    if (off + sizeof(len) > buf.size()) return false;
    std::memcpy(&len, buf.data() + off, sizeof(len));
    off += sizeof(len);
    if (off + len > buf.size()) return false;
    out.assign(reinterpret_cast<const char*>(buf.data() + off), len);
    off += len;
    return true;
}

bool readU32FromBuf(const std::vector<uint8_t>& buf, size_t& off, uint32_t& out) {
    if (off + sizeof(out) > buf.size()) return false;
    std::memcpy(&out, buf.data() + off, sizeof(out));
    off += sizeof(out);
    return true;
}

void serializeEntryToBuf(const Entry& e, std::vector<uint8_t>& out) {
    out.clear();
    appendLenPrefixedStr(out, e.getId());
    appendLenPrefixedStr(out, e.getServiceName());
    appendLenPrefixedStr(out, e.getUsername());
    appendLenPrefixedStr(out, e.getEmail());
    appendLenPrefixedStr(out, e.getPassword());
    appendLenPrefixedStr(out, e.getWebsite());
    appendU32(out, static_cast<uint32_t>(static_cast<int32_t>(e.getCategoryIndex())));
    appendLenPrefixedStr(out, e.getNotes());
    appendLenPrefixedStr(out, e.getNotes2());
    appendLenPrefixedStr(out, e.getNotes3());
    appendLenPrefixedStr(out, e.getLink());
    appendU32(out, e.getCreatedAt());
    appendU32(out, e.getUpdatedAt());
    appendU32(out, e.getExpiresAt());
}

bool deserializeEntryFromBuf(const std::vector<uint8_t>& buf, Entry& out) {
    size_t off = 0;
    std::string tmp;
    uint32_t u32 = 0;
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setId(tmp);
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setServiceName(tmp);
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setUsername(tmp);
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setEmail(tmp);
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setPassword(tmp);
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setWebsite(tmp);
    if (!readU32FromBuf(buf, off, u32)) return false; out.setCategoryIndex(static_cast<int32_t>(u32));
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setNotes(tmp);
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setNotes2(tmp);
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setNotes3(tmp);
    if (!readLenPrefixedStrFromBuf(buf, off, tmp)) return false; out.setLink(tmp);
    if (!readU32FromBuf(buf, off, u32)) return false; out.setCreatedAt(u32);
    if (!readU32FromBuf(buf, off, u32)) return false; out.setUpdatedAt(u32);
    if (!readU32FromBuf(buf, off, u32)) return false; out.setExpiresAt(u32);
    return true;
}

bool writeEncryptedEntryRecord(File& f, const Entry& e, const std::vector<uint8_t>& key, uint32_t& outOffset, uint32_t& outLength) {
    CryptoService crypto;
    std::vector<uint8_t> plain;
    serializeEntryToBuf(e, plain);

    std::vector<uint8_t> nonce = crypto.generateHardwareRandom(CryptoService::V2_NONCE_SIZE);
    std::vector<uint8_t> aad;
    std::vector<uint8_t> cipher;
    std::vector<uint8_t> tag;

    bool ok = crypto.encryptAES256GCM(plain, key, nonce, aad, cipher, tag);
    CryptoService::secureZero(plain.data(), plain.size());
    if (!ok) return false;

    outOffset = static_cast<uint32_t>(f.position());
    uint32_t cipherLen = static_cast<uint32_t>(cipher.size());
    f.write(nonce.data(), nonce.size());
    f.write(tag.data(), tag.size());
    f.write(reinterpret_cast<const uint8_t*>(&cipherLen), sizeof(cipherLen));
    if (cipherLen > 0) {
        f.write(cipher.data(), cipherLen);
    }
    outLength = static_cast<uint32_t>(f.position()) - outOffset;
    return true;
}

void skipWs(const std::string& s, size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i;
}

bool parseStr(const std::string& s, size_t& i, std::string& out) {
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
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                default: out.push_back(e); break;
            }
        } else {
            out.push_back(c);
        }
    }
    return false;
}

long parseInt(const std::string& s, size_t& i) {
    skipWs(s, i);
    bool neg = false;
    if (i < s.size() && s[i] == '-') { neg = true; ++i; }
    long v = 0;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
        v = v * 10 + (s[i] - '0');
        ++i;
    }
    return neg ? -v : v;
}

void skipVal(const std::string& s, size_t& i) {
    skipWs(s, i);
    if (i >= s.size()) return;
    if (s[i] == '"') {
        std::string tmp;
        parseStr(s, i, tmp);
    } else if (s[i] == '{' || s[i] == '[') {
        char open = s[i++];
        char close = (open == '{') ? '}' : ']';
        int depth = 1;
        bool inStr = false;
        while (i < s.size() && depth > 0) {
            char c = s[i++];
            if (inStr) {
                if (c == '\\' && i < s.size()) ++i;
                else if (c == '"') inStr = false;
            } else {
                if (c == '"') inStr = true;
                else if (c == open) ++depth;
                else if (c == close) --depth;
            }
        }
    } else {
        while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']') ++i;
    }
}
} // namespace

void EntryStore::ensureSessionKey() {
    if (!hasSessionKey_ || sessionKey_.size() != CryptoService::V2_KEY_SIZE) {
        CryptoService crypto;
        sessionKey_ = crypto.generateHardwareRandom(CryptoService::V2_KEY_SIZE);
        hasSessionKey_ = true;
    }
}

void EntryStore::clearSessionKey() {
    if (!sessionKey_.empty()) {
        CryptoService::secureZero(sessionKey_.data(), sessionKey_.size());
        sessionKey_.clear();
        sessionKey_.shrink_to_fit();
    }
    hasSessionKey_ = false;
}

bool EntryStore::begin() {
    if (mounted_) return true;
    mounted_ = SPIFFS.begin(true);
    log_e("[EntryStore] SPIFFS.begin() = %s", mounted_ ? "OK" : "FAIL");
    if (mounted_) {
        if (SPIFFS.exists(LEGACY_DATA_PATH)) {
            SPIFFS.remove(LEGACY_DATA_PATH);
        }
        if (SPIFFS.exists(DATA_PATH)) {
            SPIFFS.remove(DATA_PATH);
        }
    }
    return mounted_;
}

void EntryStore::clear() {
    index_.clear();
    index_.shrink_to_fit();
    clearSessionKey();
    if (mounted_) {
        if (SPIFFS.exists(LEGACY_DATA_PATH)) {
            SPIFFS.remove(LEGACY_DATA_PATH);
        }
        if (SPIFFS.exists(DATA_PATH)) {
            SPIFFS.remove(DATA_PATH);
        }
    }
}

bool EntryStore::loadFromPlainJson(const std::string& json) {
    if (!begin()) return false;
    clear();
    ensureSessionKey();

    File f = SPIFFS.open(DATA_PATH, FILE_WRITE);
    if (!f) {
        log_e("[EntryStore] open %s for write FAIL", DATA_PATH);
        return false;
    }

    // Locate "entries":[ in JSON without allocating any DOM
    size_t pos = json.find("\"entries\"");
    if (pos == std::string::npos) {
        f.close();
        return true;
    }
    pos = json.find('[', pos);
    if (pos == std::string::npos) {
        f.close();
        return true;
    }
    ++pos;

    std::string key, val;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == ']') break;
        if (json[pos] == ',') { ++pos; continue; }
        if (json[pos] != '{') { skipVal(json, pos); continue; }
        ++pos;

        Entry e;
        while (pos < json.size()) {
            skipWs(json, pos);
            if (pos >= json.size() || json[pos] == '}') { if (pos < json.size()) ++pos; break; }
            if (json[pos] == ',') { ++pos; continue; }
            if (!parseStr(json, pos, key)) break;
            skipWs(json, pos);
            if (pos >= json.size() || json[pos] != ':') break;
            ++pos;
            skipWs(json, pos);
            if (key == "id" && parseStr(json, pos, val)) e.setId(val);
            else if (key == "serviceName" && parseStr(json, pos, val)) e.setServiceName(val);
            else if (key == "username" && parseStr(json, pos, val)) e.setUsername(val);
            else if (key == "email" && parseStr(json, pos, val)) e.setEmail(val);
            else if (key == "password" && parseStr(json, pos, val)) e.setPassword(val);
            else if (key == "website" && parseStr(json, pos, val)) e.setWebsite(val);
            else if (key == "categoryIndex") e.setCategoryIndex((int)parseInt(json, pos));
            else if (key == "notes" && parseStr(json, pos, val)) e.setNotes(val);
            else if (key == "notes2" && parseStr(json, pos, val)) e.setNotes2(val);
            else if (key == "notes3" && parseStr(json, pos, val)) e.setNotes3(val);
            else if (key == "link" && parseStr(json, pos, val)) e.setLink(val);
            else if (key == "createdAt") e.setCreatedAt((uint32_t)parseInt(json, pos));
            else if (key == "updatedAt") e.setUpdatedAt((uint32_t)parseInt(json, pos));
            else if (key == "expiresAt") e.setExpiresAt((uint32_t)parseInt(json, pos));
            else skipVal(json, pos);
        }

        uint32_t offset = 0, length = 0;
        if (!writeEncryptedEntryRecord(f, e, sessionKey_, offset, length)) {
            f.close();
            clear();
            return false;
        }

        IndexItem item;
        item.serviceName = e.getServiceName();
        item.offset = offset;
        item.length = length;
        item.sortInitial = computeSortInitial(item.serviceName);
        index_.push_back(std::move(item));
    }

    f.close();
    std::sort(index_.begin(), index_.end(), lessIndexItem);
    log_e("[EntryStore] indexed %u encrypted entries on SPIFFS, heap=%u max=%u",
          (unsigned int)index_.size(),
          (unsigned int)ESP.getFreeHeap(),
          (unsigned int)ESP.getMaxAllocHeap());
    return true;
}

bool EntryStore::readEntry(size_t idx, Entry& out) const {
    if (!mounted_ || !hasSessionKey_ || idx >= index_.size()) return false;
    File f = SPIFFS.open(DATA_PATH, FILE_READ);
    if (!f) return false;
    if (!f.seek(index_[idx].offset, SeekSet)) {
        f.close();
        return false;
    }

    std::vector<uint8_t> nonce(CryptoService::V2_NONCE_SIZE);
    std::vector<uint8_t> tag(CryptoService::V2_TAG_SIZE);
    uint32_t cipherLen = 0;

    if (f.read(nonce.data(), nonce.size()) != nonce.size() ||
        f.read(tag.data(), tag.size()) != tag.size() ||
        f.read(reinterpret_cast<uint8_t*>(&cipherLen), sizeof(cipherLen)) != sizeof(cipherLen)) {
        f.close();
        return false;
    }

    std::vector<uint8_t> cipher(cipherLen);
    if (cipherLen > 0 && f.read(cipher.data(), cipherLen) != cipherLen) {
        f.close();
        return false;
    }
    f.close();

    CryptoService crypto;
    std::vector<uint8_t> aad;
    std::vector<uint8_t> plain;
    if (!crypto.decryptAES256GCM(cipher, sessionKey_, nonce, aad, tag, plain)) {
        return false;
    }

    bool ok = deserializeEntryFromBuf(plain, out);
    CryptoService::secureZero(plain.data(), plain.size());
    return ok;
}

namespace {
size_t utf8CharLen(unsigned char c) {
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

char computeSortInitial(const std::string& name) {
    if (name.empty()) return 0;
    unsigned char c0 = static_cast<unsigned char>(name[0]);
    if (c0 < 0x80) {
        if (c0 >= 'A' && c0 <= 'Z') return static_cast<char>(c0 + 32);
        return static_cast<char>(c0);
    }
    auto& ime = IME::getInstance();
    if (!ime.loaded()) {
        ime.begin();
    }
    size_t clen = utf8CharLen(c0);
    if (clen > name.size()) clen = name.size();
    char init = ime.getPinyinInitial(name.data(), clen);
    return init ? init : static_cast<char>(c0);
}

bool lessIgnoreCase(const std::string& a, const std::string& b) {
    size_t n = a.size() < b.size() ? a.size() : b.size();
    for (size_t i = 0; i < n; ++i) {
        unsigned char ca = static_cast<unsigned char>(a[i]);
        unsigned char cb = static_cast<unsigned char>(b[i]);
        if (ca >= 'A' && ca <= 'Z') ca += 32;
        if (cb >= 'A' && cb <= 'Z') cb += 32;
        if (ca != cb) return ca < cb;
    }
    return a.size() < b.size();
}

bool lessIndexItem(const EntryStore::IndexItem& a, const EntryStore::IndexItem& b) {
    unsigned char ia = static_cast<unsigned char>(a.sortInitial);
    unsigned char ib = static_cast<unsigned char>(b.sortInitial);
    if (ia != ib) return ia < ib;
    return lessIgnoreCase(a.serviceName, b.serviceName);
}

void appendJsonEscaped(std::string& out, const std::string& s) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
            case '"': out.append("\\\""); break;
            case '\\': out.append("\\\\"); break;
            case '\b': out.append("\\b"); break;
            case '\f': out.append("\\f"); break;
            case '\n': out.append("\\n"); break;
            case '\r': out.append("\\r"); break;
            case '\t': out.append("\\t"); break;
            default:
                if (c < 0x20) {
                    char buf[7];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out.append(buf);
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
        }
    }
    out.push_back('"');
}

size_t escapedJsonLen(const std::string& s) {
    size_t n = 2; // quotes
    for (unsigned char c : s) {
        switch (c) {
            case '"': case '\\': case '\b': case '\f': case '\n': case '\r': case '\t':
                n += 2;
                break;
            default:
                n += (c < 0x20) ? 6 : 1;
                break;
        }
    }
    return n;
}
} // namespace

bool EntryStore::addEntry(const Entry& entry) {
    if (!begin()) return false;
    ensureSessionKey();
    File f = SPIFFS.open(DATA_PATH, FILE_APPEND);
    if (!f) {
        f = SPIFFS.open(DATA_PATH, FILE_WRITE);
        if (!f) {
            log_e("[EntryStore] addEntry open FAIL");
            return false;
        }
    }
    uint32_t offset = 0, length = 0;
    if (!writeEncryptedEntryRecord(f, entry, sessionKey_, offset, length)) {
        f.close();
        return false;
    }
    f.close();

    IndexItem item;
    item.serviceName = entry.getServiceName();
    item.offset = offset;
    item.length = length;
    item.sortInitial = computeSortInitial(item.serviceName);

    auto it = index_.begin();
    while (it != index_.end() && lessIndexItem(*it, item)) {
        ++it;
    }
    index_.insert(it, std::move(item));
    return true;
}

bool EntryStore::updateEntry(size_t idx, const Entry& entry) {
    if (!mounted_ || !hasSessionKey_ || idx >= index_.size()) return false;
    File f = SPIFFS.open(DATA_PATH, FILE_APPEND);
    if (!f) {
        log_e("[EntryStore] updateEntry open FAIL");
        return false;
    }
    uint32_t offset = 0, length = 0;
    if (!writeEncryptedEntryRecord(f, entry, sessionKey_, offset, length)) {
        f.close();
        return false;
    }
    f.close();

    std::string oldName = index_[idx].serviceName;
    IndexItem item;
    item.serviceName = entry.getServiceName();
    item.offset = offset;
    item.length = length;
    item.sortInitial = computeSortInitial(item.serviceName);

    if (oldName == item.serviceName) {
        index_[idx] = std::move(item);
    } else {
        index_.erase(index_.begin() + idx);
        auto it = index_.begin();
        while (it != index_.end() && lessIndexItem(*it, item)) {
            ++it;
        }
        index_.insert(it, std::move(item));
    }
    return true;
}

bool EntryStore::updateEntryById(const std::string& id, const Entry& entry) {
    if (id.empty()) return false;
    Entry tmp;
    for (size_t i = 0; i < index_.size(); ++i) {
        if (readEntry(i, tmp) && tmp.getId() == id) {
            return updateEntry(i, entry);
        }
    }
    return false;
}

bool EntryStore::deleteEntry(size_t idx) {
    if (idx >= index_.size()) return false;
    index_.erase(index_.begin() + idx);
    return true;
}

bool EntryStore::deleteEntryById(const std::string& id) {
    if (id.empty()) return false;
    Entry tmp;
    for (size_t i = 0; i < index_.size(); ++i) {
        if (readEntry(i, tmp) && tmp.getId() == id) {
            return deleteEntry(i);
        }
    }
    return false;
}

bool EntryStore::exportToJson(std::string& outJson, const std::vector<Category>& categories) const {
    outJson.clear();
    if (!mounted_) return false;

    // Pass 1: compute exact size to avoid reallocations
    size_t exact = strlen("{\"entries\":[],\"categories\":[]}");
    Entry e;
    for (size_t i = 0; i < index_.size(); ++i) {
        if (!readEntry(i, e)) continue;
        if (i > 0) exact += 1;
        exact += strlen("{\"id\":,\"serviceName\":,\"username\":,\"email\":,\"password\":,\"website\":,\"categoryIndex\":,\"notes\":,\"notes2\":,\"notes3\":,\"link\":,\"createdAt\":,\"updatedAt\":,\"expiresAt\":}");
        exact += escapedJsonLen(e.getId()) + escapedJsonLen(e.getServiceName())
               + escapedJsonLen(e.getUsername()) + escapedJsonLen(e.getEmail())
               + escapedJsonLen(e.getPassword()) + escapedJsonLen(e.getWebsite())
               + escapedJsonLen(e.getNotes()) + escapedJsonLen(e.getNotes2())
               + escapedJsonLen(e.getNotes3()) + escapedJsonLen(e.getLink());
        char numBuf[16];
        exact += snprintf(numBuf, sizeof(numBuf), "%d", e.getCategoryIndex());
        exact += snprintf(numBuf, sizeof(numBuf), "%u", (unsigned int)e.getCreatedAt());
        exact += snprintf(numBuf, sizeof(numBuf), "%u", (unsigned int)e.getUpdatedAt());
        exact += snprintf(numBuf, sizeof(numBuf), "%u", (unsigned int)e.getExpiresAt());
    }
    for (size_t i = 0; i < categories.size(); ++i) {
        if (i > 0) exact += 1;
        exact += strlen("{\"index\":,\"name\":}");
        char numBuf[16];
        exact += snprintf(numBuf, sizeof(numBuf), "%d", categories[i].getIndex());
        exact += escapedJsonLen(categories[i].getName());
    }

    try {
        outJson.reserve(exact + 16);
    } catch (const std::bad_alloc&) {
        log_e("[EntryStore] exportToJson reserve(%u) FAIL heap=%u max=%u",
              (unsigned int)exact, (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
        return false;
    }

    // Pass 2: stream write JSON
    outJson.append("{\"entries\":[");
    bool first = true;
    char numBuf[16];
    for (size_t i = 0; i < index_.size(); ++i) {
        if (!readEntry(i, e)) continue;
        if (!first) outJson.push_back(',');
        first = false;
        outJson.append("{\"id\":"); appendJsonEscaped(outJson, e.getId());
        outJson.append(",\"serviceName\":"); appendJsonEscaped(outJson, e.getServiceName());
        outJson.append(",\"username\":"); appendJsonEscaped(outJson, e.getUsername());
        outJson.append(",\"email\":"); appendJsonEscaped(outJson, e.getEmail());
        outJson.append(",\"password\":"); appendJsonEscaped(outJson, e.getPassword());
        outJson.append(",\"website\":"); appendJsonEscaped(outJson, e.getWebsite());
        snprintf(numBuf, sizeof(numBuf), "%d", e.getCategoryIndex());
        outJson.append(",\"categoryIndex\":"); outJson.append(numBuf);
        outJson.append(",\"notes\":"); appendJsonEscaped(outJson, e.getNotes());
        outJson.append(",\"notes2\":"); appendJsonEscaped(outJson, e.getNotes2());
        outJson.append(",\"notes3\":"); appendJsonEscaped(outJson, e.getNotes3());
        outJson.append(",\"link\":"); appendJsonEscaped(outJson, e.getLink());
        snprintf(numBuf, sizeof(numBuf), "%u", (unsigned int)e.getCreatedAt());
        outJson.append(",\"createdAt\":"); outJson.append(numBuf);
        snprintf(numBuf, sizeof(numBuf), "%u", (unsigned int)e.getUpdatedAt());
        outJson.append(",\"updatedAt\":"); outJson.append(numBuf);
        snprintf(numBuf, sizeof(numBuf), "%u", (unsigned int)e.getExpiresAt());
        outJson.append(",\"expiresAt\":"); outJson.append(numBuf);
        outJson.push_back('}');
    }
    outJson.append("],\"categories\":[");
    for (size_t i = 0; i < categories.size(); ++i) {
        if (i > 0) outJson.push_back(',');
        snprintf(numBuf, sizeof(numBuf), "%d", categories[i].getIndex());
        outJson.append("{\"index\":"); outJson.append(numBuf);
        outJson.append(",\"name\":"); appendJsonEscaped(outJson, categories[i].getName());
        outJson.push_back('}');
    }
    outJson.append("]}");
    return true;
}
