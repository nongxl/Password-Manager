#include "CsvService.h"
#include <sstream>
#include <algorithm>

std::vector<std::string> CsvService::parseCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string currentField;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                currentField += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ',' && !inQuotes) {
            fields.push_back(currentField);
            currentField.clear();
        } else {
            if (c != '\r') {
                currentField += c;
            }
        }
    }
    fields.push_back(currentField);
    return fields;
}

std::vector<Entry> CsvService::parseCsvContent(const std::string& csvData) {
    std::vector<Entry> entries;
    std::stringstream ss(csvData);
    std::string line;

    // Header index mapping
    int titleIdx = -1, userIdx = -1, emailIdx = -1, pwdIdx = -1, webIdx = -1, noteIdx = -1;

    bool isFirstLine = true;
    while (std::getline(ss, line)) {
        if (line.empty()) continue;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        auto fields = parseCsvLine(line);
        if (isFirstLine) {
            isFirstLine = false;
            for (size_t i = 0; i < fields.size(); ++i) {
                std::string header = fields[i];
                std::transform(header.begin(), header.end(), header.begin(), ::tolower);
                // Clean quotes or whitespace around header
                header.erase(0, header.find_first_not_of(" \"\r\n\t"));
                header.erase(header.find_last_not_of(" \"\r\n\t") + 1);

                if (header == "title" || (titleIdx == -1 && (header.find("title") != std::string::npos || header.find("name") != std::string::npos))) {
                    titleIdx = i;
                } else if (header == "username" || (userIdx == -1 && (header.find("user") != std::string::npos || header.find("login") != std::string::npos))) {
                    userIdx = i;
                } else if (header == "email" || (emailIdx == -1 && (header.find("email") != std::string::npos || header.find("mail") != std::string::npos))) {
                    emailIdx = i;
                } else if (header == "password" || (pwdIdx == -1 && header.find("pass") != std::string::npos)) {
                    pwdIdx = i;
                } else if (header == "website" || (webIdx == -1 && (header.find("web") != std::string::npos || header.find("url") != std::string::npos || header.find("link") != std::string::npos))) {
                    webIdx = i;
                } else if (header == "note" || header == "notes" || (noteIdx == -1 && header.find("note") != std::string::npos)) {
                    noteIdx = i;
                }
            }
            continue;
        }

        std::string title = (titleIdx >= 0 && titleIdx < (int)fields.size()) ? fields[titleIdx] : "";
        std::string username = (userIdx >= 0 && userIdx < (int)fields.size()) ? fields[userIdx] : "";
        std::string email = (emailIdx >= 0 && emailIdx < (int)fields.size()) ? fields[emailIdx] : "";
        std::string password = (pwdIdx >= 0 && pwdIdx < (int)fields.size()) ? fields[pwdIdx] : "";
        std::string website = (webIdx >= 0 && webIdx < (int)fields.size()) ? fields[webIdx] : "";
        std::string note = (noteIdx >= 0 && noteIdx < (int)fields.size()) ? fields[noteIdx] : "";

        if (title.empty() && username.empty() && password.empty() && email.empty() && website.empty()) {
            continue;
        }

        Entry entry(title, username, email, password, website, note);
        entries.push_back(entry);
    }

    return entries;
}
