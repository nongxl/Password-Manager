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

    DeserializationError error = deserializeJson(doc, jsonContent);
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

bool JsonTransformer::extractEntriesAndCategoriesFromJson(const std::string& jsonContent, std::vector<Entry>& outEntries, std::vector<Category>& outCategories) {
    JsonDocument doc;

    DeserializationError error = deserializeJson(doc, jsonContent);
    if (error) {
        return false;
    }

    JsonArray categoriesArray = doc["categories"].as<JsonArray>();
    if (categoriesArray) {
        outCategories.reserve(categoriesArray.size());
        for (JsonObject categoryObj : categoriesArray) {
            Category category;
            category.setIndex(categoryObj["index"] | 0);
            category.setName(categoryObj["name"] | "");
            category.setColorCode(categoryObj["colorCode"] | "");
            category.setIconPath(categoryObj["iconPath"] | "");

            outCategories.push_back(category);
        }
    }

    JsonArray entriesArray = doc["entries"].as<JsonArray>();
    if (entriesArray) {
        outEntries.reserve(entriesArray.size());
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

            outEntries.push_back(entry);
        }
    }

    return true;
}

std::string JsonTransformer::mergeEntriesAndCategoriesToJson(std::vector<Entry>& entries, std::vector<Category>& categories) {
    // Print memory status before document creation
    Serial.printf("[Memory] Save started. Free heap: %d, Max alloc block: %d\n", ESP.getFreeHeap(), ESP.getMaxAllocHeap());

    JsonDocument doc;
    JsonObject root = doc.to<JsonObject>();

    JsonArray categoriesArray = root.createNestedArray("categories");
    for (auto& category : categories) {
        JsonObject categoryObj = categoriesArray.createNestedObject();
        categoryObj["index"] = category.getIndex();
        categoryObj["name"] = category.getName();
        categoryObj["colorCode"] = category.getColorCode();
        categoryObj["iconPath"] = category.getIconPath();
        
        // Reset the category element to free up its heap string members immediately
        category = Category();
    }

    JsonArray entriesArray = root.createNestedArray("entries");
    for (auto& entry : entries) {
        JsonObject entryObj = entriesArray.createNestedObject();
        entryObj["id"] = entry.getId();
        entryObj["serviceName"] = entry.getServiceName();
        entryObj["username"] = entry.getUsername();
        entryObj["email"] = entry.getEmail();
        entryObj["password"] = entry.getPassword();
        entryObj["website"] = entry.getWebsite();
        entryObj["categoryIndex"] = entry.getCategoryIndex();
        entryObj["notes"] = entry.getNotes();
        entryObj["notes2"] = entry.getNotes2();
        entryObj["notes3"] = entry.getNotes3();
        entryObj["link"] = entry.getLink();
        entryObj["createdAt"] = static_cast<long>(entry.getCreatedAt());
        entryObj["updatedAt"] = static_cast<long>(entry.getUpdatedAt());
        entryObj["expiresAt"] = static_cast<long>(entry.getExpiresAt());

        // Reset the entry element to free up its heap string members immediately
        entry = Entry();
    }

    // Free vectors memory block itself
    entries.clear(); entries.shrink_to_fit();
    categories.clear(); categories.shrink_to_fit();

    Serial.printf("[Memory] Document built. Free heap: %d, Max alloc block: %d\n", ESP.getFreeHeap(), ESP.getMaxAllocHeap());

    std::string jsonContent;
    size_t requiredSize = measureJson(doc);
    Serial.printf("[Memory] Measuring JSON: %d bytes needed.\n", requiredSize);
    
    // Allocate jsonContent with check
    if (ESP.getMaxAllocHeap() < requiredSize + 16) {
        Serial.println("[Memory] ERROR: Not enough continuous heap memory to reserve jsonContent!");
    }
    
    jsonContent.reserve(requiredSize + 16);
    serializeJson(doc, jsonContent);

    Serial.printf("[Memory] Serialization done. Free heap: %d, Max alloc block: %d\n", ESP.getFreeHeap(), ESP.getMaxAllocHeap());
    return jsonContent;
}