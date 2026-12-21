#include "EntryService.h"

bool EntryService::isEntryExpired(const Entry& entry) {
    if (entry.getExpiresAt() == 0) return false;
    return std::time(nullptr) > entry.getExpiresAt();
}

void EntryService::addEntry(const Entry& entry) {
    repository.addEntry(entry);
}

void EntryService::deleteEntry(const Entry& entry) {
    repository.deleteEntry(entry);
}

bool EntryService::updateEntry(const Entry& oldEntry, const Entry& newEntry) {
    return repository.updateEntry(oldEntry, newEntry);
}

Entry EntryService::findEntryById(const std::string& id) {
    auto entry = repository.findEntryById(id);
    return entry;
}

std::vector<Entry> EntryService::getAllEntries() {
    return repository.getAllEntries();
}

const std::vector<Entry>& EntryService::getAllEntriesRef() const {
    return repository.getAllEntries();
}

void EntryService::setEntries(std::vector<Entry>& ents) {
    repository.setEntries(ents);
}

std::string EntryService::getVaultName() {
    return repository.getContainerName();
}

void EntryService::setContainerName(std::string& name) {
    repository.setContainerName(name);
}

Entry EntryService::getEmptyEntry() {
    return Entry();
}

std::vector<Entry> EntryService::getEmptyEntries(size_t count) {
    std::vector<Entry> entries;
    entries.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        entries.push_back(Entry());
    }

    return entries;
}

bool EntryService::updateField(Entry& entry, const Field& field) {
    const std::string& fieldName = field.getLabel();
    const std::string& newValue = field.getValue();
    Entry originalEntry = entry;

    if (fieldName == "Title" || fieldName == "标题") {
        entry.setServiceName(newValue);
    } else if (fieldName == "User" || fieldName == "账号") {
        entry.setUsername(newValue);
    } else if (fieldName == "Mail" || fieldName == "邮箱") {
        entry.setEmail(newValue);
    } else if (fieldName == "Pass" || fieldName == "密码") {
        entry.setPassword(newValue);
    } else if (fieldName == "Web" || fieldName == "网址") {
        entry.setWebsite(newValue);
    } else if (fieldName == "Note" || fieldName == "备注") {
        entry.setNotes(newValue);
    } else {
        return false;
    }

    return repository.updateEntry(originalEntry, entry);
}
