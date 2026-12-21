#ifndef ENTRY_STORE_H
#define ENTRY_STORE_H

#include <cstdint>
#include <string>
#include <vector>
#include <Models/Entry.h>
#include <Models/Category.h>

/**
 * @brief Lightweight index-in-RAM + body-on-SPIFFS entry store.
 * Keeps only serviceName + file offset/length in RAM (~4KB for 145 entries)
 * instead of holding full Entry vectors (~90KB+) on heap.
 */
class EntryStore {
public:
    struct IndexItem {
        std::string serviceName;
        uint32_t offset = 0;
        uint32_t length = 0;
    };

    static EntryStore& getInstance() {
        static EntryStore instance;
        return instance;
    }

    bool begin();
    bool isMounted() const { return mounted_; }

    bool loadFromPlainJson(const std::string& json);
    void clear();

    size_t count() const { return index_.size(); }
    const std::vector<IndexItem>& index() const { return index_; }
    bool readEntry(size_t idx, Entry& out) const;
    bool addEntry(const Entry& entry);
    bool updateEntry(size_t idx, const Entry& entry);
    bool updateEntryById(const std::string& id, const Entry& entry);
    bool deleteEntry(size_t idx);
    bool deleteEntryById(const std::string& id);
    bool exportToJson(std::string& outJson, const std::vector<Category>& categories) const;

private:
    EntryStore() = default;
    EntryStore(const EntryStore&) = delete;
    EntryStore& operator=(const EntryStore&) = delete;

    static constexpr const char* DATA_PATH = "/vault_plain.bin";
    bool mounted_ = false;
    std::vector<IndexItem> index_;
};

#endif // ENTRY_STORE_H
