#include "VerticalSelector.h"
#include <algorithm>
#include <cctype>

VerticalSelector::VerticalSelector(IView& display, IInput& input, InactivityManager& inactivityManager)
    : display(display), input(input), inactivityManager(inactivityManager) {}


int VerticalSelector::select(
        const std::string& title, 
        const std::vector<std::string>& options, 
        bool subMenu, 
        bool searchBar, 
        const std::vector<std::string>& options2,
        const std::vector<std::string>& shortcuts, 
        bool visibleMention,
        bool handleInactivity) 
{
    int currentIndex = 0;
    int lastIndex = -1;
    int lastQuerySize = 0;
    char key = KEY_NONE;
    std::string searchQuery;
    std::vector<std::string> filteredOptions = options;
    inactivityManager.reset();

    while (true) {
        // Inactivity
        if (handleInactivity) {
            inactivityManager.update();
            if (inactivityManager.getVaultIsLocked()) {return -1;}
        }

        static unsigned long lastScrollTime = 0;
        bool timeToScroll = false;
        bool isLong = false;
        if (currentIndex >= 0 && currentIndex < (int)filteredOptions.size()) {
            if (filteredOptions[currentIndex].size() > 14) {
                isLong = true;
            }
        }
        if (isLong && (millis() - lastScrollTime > 250)) {
            timeToScroll = true;
            lastScrollTime = millis();
        }

        // Display the current options and selection
        if (lastIndex != currentIndex || lastQuerySize != (int)searchQuery.size() || timeToScroll) {
            size_t visibleRows = visibleMention ? 3 : 4;
            display.topBar(searchQuery.empty() ? title : searchQuery, subMenu, searchBar);
            display.verticalSelection(filteredOptions, currentIndex, visibleRows, options2, shortcuts, visibleMention);
            lastIndex = currentIndex;
            lastQuerySize = searchQuery.size();
        }

        // Capture user input
        key = input.handler();

        if (handleInactivity && key != KEY_NONE) {
            inactivityManager.reset();
        }

        // Verify shortcuts
        if (!shortcuts.empty()) {
            int shortcutIndex = checkShortcut(shortcuts, key);
            if (shortcutIndex != -1) {
                return shortcutIndex;
            }
        }

        switch (key) {
            case KEY_ARROW_UP:
                currentIndex = (currentIndex > 0) ? currentIndex - 1 : filteredOptions.size() - 1;
                break;
            case KEY_ARROW_DOWN:
                currentIndex = (currentIndex < filteredOptions.size() - 1) ? currentIndex + 1 : 0;
                break;
            case KEY_OK:
                for (size_t i = 0; i < options.size(); ++i) {
                    if (options[i] == filteredOptions[currentIndex]) {
                        return i;
                    }
                }
                break;
            case KEY_ESC_CUSTOM:
            case KEY_ARROW_LEFT: // Back
                return -1;
            case KEY_DEL: // Backspace for text search
                if (searchBar && !searchQuery.empty()) {
                    searchQuery.pop_back();
                    filteredOptions = filterOptions(options, searchQuery);
                    currentIndex = 0;
                } else {
                    filteredOptions = options;
                }
                break;
            default:
                if (searchBar && std::isalnum(key)) {
                    searchQuery += key;
                    filteredOptions = filterOptions(options, searchQuery);
                    currentIndex = 0;
                }
                
                break;
        }
    }
}

std::string VerticalSelector::toLowerCase(const std::string& input) {
    std::string result = input;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

std::vector<std::string> VerticalSelector::filterOptions(const std::vector<std::string>& options, const std::string& query) {
    std::vector<std::string> filtered;
    std::string lowerQuery = toLowerCase(query);
    for (const auto& option : options) {
        if (toLowerCase(option).find(lowerQuery) != std::string::npos) {
            filtered.push_back(option);
        }
    }
    return filtered;
}

int VerticalSelector::checkShortcut(const std::vector<std::string>& shortcuts, char key) {
    for (size_t i = 0; i < shortcuts.size(); ++i) {
        if (!shortcuts[i].empty() && std::tolower(key) == std::tolower(shortcuts[i][0])) {
            return i; // Retourne l'index du raccourci correspondant
        }
    }
    return -1; // Aucun raccourci correspondant trouvé
}

int VerticalSelector::selectWithEntries(const std::string& title, const std::vector<Entry>& entries, bool subMenu, bool handleInactivity) {
    int currentIndex = 0;
    int lastIndex = -1;
    int lastQuerySize = -1;
    bool isSearching = !currentSearchQuery.empty();
    char key = KEY_NONE;
    std::string searchQuery = currentSearchQuery;

    std::vector<size_t> filteredIndices;
    filteredIndices.reserve(entries.size());
    
    if (isSearching) {
        std::string lowerQ = toLowerCase(searchQuery);
        for (size_t i = 0; i < entries.size(); ++i) {
            const auto& e = entries[i];
            if (lowerQ.empty() ||
                toLowerCase(e.getServiceName()).find(lowerQ) != std::string::npos ||
                toLowerCase(e.getUsername()).find(lowerQ) != std::string::npos ||
                toLowerCase(e.getEmail()).find(lowerQ) != std::string::npos ||
                toLowerCase(e.getWebsite()).find(lowerQ) != std::string::npos ||
                toLowerCase(e.getNotes()).find(lowerQ) != std::string::npos) {
                filteredIndices.push_back(i);
            }
        }
    } else {
        for (size_t i = 0; i < entries.size(); ++i) filteredIndices.push_back(i);
    }

    inactivityManager.reset();

    while (true) {
        if (handleInactivity) {
            inactivityManager.update();
            if (inactivityManager.getVaultIsLocked()) {
                currentSearchQuery.clear();
                return -1;
            }
        }

        std::vector<std::string> currentDisplayOptions;
        currentDisplayOptions.reserve(filteredIndices.size());
        for (size_t idx : filteredIndices) {
            currentDisplayOptions.push_back(entries[idx].getServiceName());
        }

        static unsigned long lastScrollTime = 0;
        bool timeToScroll = false;
        bool isLong = false;
        if (currentIndex >= 0 && currentIndex < (int)currentDisplayOptions.size()) {
            if (currentDisplayOptions[currentIndex].size() > 14) {
                isLong = true;
            }
        }
        if (isLong && (millis() - lastScrollTime > 250)) {
            timeToScroll = true;
            lastScrollTime = millis();
        }

        if (lastIndex != currentIndex || lastQuerySize != (int)searchQuery.size() || timeToScroll) {
            display.topBar(isSearching ? ("Find: " + searchQuery) : title, subMenu, isSearching);
            display.verticalSelection(currentDisplayOptions, currentIndex, 4, {}, {}, false);
            lastIndex = currentIndex;
            lastQuerySize = searchQuery.size();
        }

        key = input.handler();

        if (handleInactivity && key != KEY_NONE) {
            inactivityManager.reset();
        }

        if (key == KEY_ARROW_UP) {
            if (!filteredIndices.empty()) {
                currentIndex = (currentIndex > 0) ? currentIndex - 1 : filteredIndices.size() - 1;
            }
        } else if (key == KEY_ARROW_DOWN) {
            if (!filteredIndices.empty()) {
                currentIndex = (currentIndex < filteredIndices.size() - 1) ? currentIndex + 1 : 0;
            }
        } else if (key == KEY_OK) {
            if (!filteredIndices.empty() && currentIndex >= 0 && currentIndex < (int)filteredIndices.size()) {
                currentSearchQuery = searchQuery;
                return filteredIndices[currentIndex];
            }
            currentSearchQuery.clear();
            return -1;
        } else if (key == KEY_ESC_CUSTOM || key == KEY_ARROW_LEFT) {
            if (isSearching) {
                isSearching = false;
                searchQuery.clear();
                currentSearchQuery.clear();
                filteredIndices.clear();
                for (size_t i = 0; i < entries.size(); ++i) filteredIndices.push_back(i);
                currentIndex = 0;
                lastQuerySize = -1;
            } else {
                currentSearchQuery.clear();
                return -1;
            }
        } else if (key == KEY_DEL) {
            if (isSearching && !searchQuery.empty()) {
                searchQuery.pop_back();
                currentSearchQuery = searchQuery;
                goto do_filter;
            }
        } else if (std::isprint((unsigned char)key) && key != ' ') {
            if (!isSearching) {
                isSearching = true;
                searchQuery.clear();
            }
            searchQuery += key;
            currentSearchQuery = searchQuery;
            goto do_filter;
        }

        continue;

    do_filter:
        filteredIndices.clear();
        std::string lowerQ = toLowerCase(searchQuery);
        for (size_t i = 0; i < entries.size(); ++i) {
            const auto& e = entries[i];
            if (lowerQ.empty() ||
                toLowerCase(e.getServiceName()).find(lowerQ) != std::string::npos ||
                toLowerCase(e.getUsername()).find(lowerQ) != std::string::npos ||
                toLowerCase(e.getEmail()).find(lowerQ) != std::string::npos ||
                toLowerCase(e.getWebsite()).find(lowerQ) != std::string::npos ||
                toLowerCase(e.getNotes()).find(lowerQ) != std::string::npos) {
                filteredIndices.push_back(i);
            }
        }
        currentIndex = 0;
    }
}

