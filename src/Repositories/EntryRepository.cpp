#include "EntryRepository.h"

void EntryRepository::addEntry(const Entry& entry) {
    auto lowerCmp = [](const std::string& a, const std::string& b) {
        size_t len = a.size() < b.size() ? a.size() : b.size();
        for (size_t i = 0; i < len; ++i) {
            unsigned char ca = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(a[i])));
            unsigned char cb = static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(b[i])));
            if (ca != cb) return ca < cb;
        }
        return a.size() < b.size();
    };
    auto it = std::lower_bound(entries.begin(), entries.end(), entry,
                               [&lowerCmp](const Entry& lhs, const Entry& rhs) {
                                   return lowerCmp(lhs.getServiceName(), rhs.getServiceName());
                               });
    entries.insert(it, entry);
}

const std::vector<Entry>& EntryRepository::getAllEntries() const {
    return entries;
}

void EntryRepository::setEntries(std::vector<Entry>& ents) {
    entries.swap(ents);
    ents.clear();
    ents.shrink_to_fit();
}

const Entry& EntryRepository::findEntryById(const std::string& id) const {
    static const Entry emptyEntry;
    for (const auto& entry : entries) {
        if (entry.getId() == id) {
            return entry;
        }
    }
    return emptyEntry;
}

bool EntryRepository::deleteEntry(const Entry& entry) {
    auto it = std::remove_if(entries.begin(), entries.end(),
                             [&entry](const Entry& currentEntry) {
                                 return currentEntry.getServiceName() == entry.getServiceName() &&
                                        currentEntry.getUsername() == entry.getUsername();
                             });
    if (it != entries.end()) {
        entries.erase(it, entries.end());
        return true;
    }
    return false;
}

bool EntryRepository::updateEntry(const Entry& oldEntry, const Entry& newEntry) {
    for (auto& entry : entries) {
        if (entry.getServiceName() == oldEntry.getServiceName() &&
            entry.getUsername() == oldEntry.getUsername() &&
            entry.getPassword() == oldEntry.getPassword() &&
            entry.getNotes() == oldEntry.getNotes()) {
            entry = newEntry;
            return true;
        }
    }
    return false;
}


std::string EntryRepository::getContainerName() {
    return containerName;
}

void EntryRepository::setContainerName(std::string& name) {
    containerName = name;
}
