#include "VerticalSelector.h"
#include <algorithm>
#include <cctype>
#include "Services/IME/IME.h"
#include <M5Cardputer.h>

static void popBackUtf8(std::string& str) {
    if (str.empty()) return;
    while (!str.empty() && ((str.back() & 0xC0) == 0x80)) {
        str.pop_back();
    }
    if (!str.empty()) {
        str.pop_back();
    }
}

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
    IME& ime = IME::getInstance();
    ime.begin();
    ime.setActive(false);

    int currentIndex = 0;
    int lastIndex = -1;
    int lastQuerySize = 0;
    char key = KEY_NONE;
    std::string searchQuery;
    std::vector<std::string> filteredOptions = options;
    inactivityManager.reset();

    std::string lastCompStr = "";
    bool lastImeActive = false;

    display.triggerTransition(1);

    while (true) {
        // Inactivity
        if (handleInactivity) {
            inactivityManager.update();
            if (inactivityManager.getVaultIsLocked()) {return -1;}
        }

        // Detect IME status or composition change to trigger refresh
        bool imeChanged = (ime.active() != lastImeActive) || (std::string(ime.composition().c_str()) != lastCompStr);

        // Display the current options and selection
        if (lastIndex != currentIndex || lastQuerySize != (int)searchQuery.size() || imeChanged) {
            size_t visibleRows = visibleMention ? 3 : 4;
            display.topBar(searchQuery.empty() ? title : searchQuery, subMenu, searchBar);
            display.verticalSelection(filteredOptions, currentIndex, visibleRows, options2, shortcuts, visibleMention);
            lastIndex = currentIndex;
            lastQuerySize = searchQuery.size();
            lastCompStr = ime.composition().c_str();
            lastImeActive = ime.active();
        } else if (display.isAnimating()) {
            display.animateFrame();
        }

        // Capture user input
        key = input.handler();

        if (handleInactivity && key != KEY_NONE) {
            inactivityManager.reset();
        }

        if (key != KEY_NONE) {
            // 1. Let IME handle the key strictly if it is active
            if (searchBar && ime.active()) {
                String committed = "";
                bool took = ime.handleKey(key, committed);
                if (took) {
                    if (committed.length() > 0) {
                        searchQuery += committed.c_str();
                        filteredOptions = filterOptions(options, searchQuery);
                        currentIndex = 0;
                        
                        // Wait for key release to prevent physical debounce leakage
                        M5Cardputer.update();
                        while (M5Cardputer.Keyboard.isPressed()) {
                            M5Cardputer.update();
                            delay(5);
                        }
                    }
                    lastIndex = -1; // force refresh
                    continue;
                }
            }

            // Toggle input method (Ctrl key press)
            if (key == KEY_IME_TOGGLE) {
                ime.toggle();
                lastIndex = -1; // force display redraw to show status Indicator
                continue;
            }

            // Verify shortcuts
            if (!shortcuts.empty()) {
                int shortcutIndex = checkShortcut(shortcuts, key);
                if (shortcutIndex != -1) {
                    return shortcutIndex;
                }
            }

            // Handle Backspace for text search
            if (key == KEY_DEL) {
                if (searchBar) {
                    if (!searchQuery.empty()) {
                        popBackUtf8(searchQuery);
                        filteredOptions = filterOptions(options, searchQuery);
                        currentIndex = 0;
                    } else {
                        filteredOptions = options;
                    }
                }
                continue;
            }

            switch (key) {
                case KEY_ARROW_UP:
                    if (filteredOptions.empty()) break;
                    if (currentIndex == 0) display.triggerBoundaryBump(-1);
                    currentIndex = (currentIndex > 0) ? currentIndex - 1 : filteredOptions.size() - 1;
                    break;
                case KEY_ARROW_DOWN:
                    if (filteredOptions.empty()) break;
                    if (currentIndex == (int)filteredOptions.size() - 1) display.triggerBoundaryBump(1);
                    currentIndex = (currentIndex < (int)filteredOptions.size() - 1) ? currentIndex + 1 : 0;
                    break;
                case KEY_OK:
                    display.triggerPressFeedback();
                    display.playQuickFeedback(75);
                    for (size_t i = 0; i < options.size(); ++i) {
                        if (options[i] == filteredOptions[currentIndex]) {
                            return i;
                        }
                    }
                    break;
                case KEY_ESC_CUSTOM:
                case KEY_ARROW_LEFT: // Back
                    display.triggerNudge(6.0f, 0.0f);
                    display.playQuickFeedback(60);
                    return -1;
                default:
                    // Normal English typing input
                    if (searchBar && std::isprint((unsigned char)key) && key != ' ') {
                        searchQuery += key;
                        filteredOptions = filterOptions(options, searchQuery);
                        currentIndex = 0;
                    }
                    break;
            }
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
    IME& ime = IME::getInstance();
    ime.begin();
    ime.setActive(false);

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

    std::string lastCompStr = "";
    bool lastImeActive = false;

    display.triggerTransition(1);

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

        // Detect IME status or composition change to trigger refresh
        bool imeChanged = (ime.active() != lastImeActive) || (std::string(ime.composition().c_str()) != lastCompStr);

        if (lastIndex != currentIndex || lastQuerySize != (int)searchQuery.size() || imeChanged) {
            display.topBar(isSearching ? ("Find: " + searchQuery) : title, subMenu, isSearching);
            display.verticalSelection(currentDisplayOptions, currentIndex, 4, {}, {}, false);
            lastIndex = currentIndex;
            lastQuerySize = searchQuery.size();
            lastCompStr = ime.composition().c_str();
            lastImeActive = ime.active();
        } else if (display.isAnimating()) {
            display.animateFrame();
        }

        key = input.handler();

        if (handleInactivity && key != KEY_NONE) {
            inactivityManager.reset();
        }

        if (key != KEY_NONE) {
            // 1. Let IME handle the key strictly if it is active
            if (ime.active()) {
                String committed = "";
                bool took = ime.handleKey(key, committed);
                if (took) {
                    if (committed.length() > 0) {
                        if (!isSearching) {
                            isSearching = true;
                            searchQuery.clear();
                        }
                        searchQuery += committed.c_str();
                        currentSearchQuery = searchQuery;

                        // Wait for key release to prevent physical debounce leakage
                        M5Cardputer.update();
                        while (M5Cardputer.Keyboard.isPressed()) {
                            M5Cardputer.update();
                            delay(5);
                        }

                        goto do_filter;
                    }
                    lastIndex = -1; // force refresh
                    continue;
                }
            }

            // Toggle input method (Ctrl key press)
            if (key == KEY_IME_TOGGLE) {
                ime.toggle();
                lastIndex = -1; // force display redraw to show status Indicator
                continue;
            }

            if (key == KEY_ARROW_UP) {
                if (!filteredIndices.empty()) {
                    if (currentIndex == 0) display.triggerBoundaryBump(-1);
                    currentIndex = (currentIndex > 0) ? currentIndex - 1 : filteredIndices.size() - 1;
                }
            } else if (key == KEY_ARROW_DOWN) {
                if (!filteredIndices.empty()) {
                    if (currentIndex == (int)filteredIndices.size() - 1) display.triggerBoundaryBump(1);
                    currentIndex = (currentIndex < (int)filteredIndices.size() - 1) ? currentIndex + 1 : 0;
                }
            } else if (key == KEY_OK) {
                display.triggerPressFeedback();
                display.playQuickFeedback(75);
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
                    display.triggerNudge(6.0f, 0.0f);
                    display.playQuickFeedback(60);
                    currentSearchQuery.clear();
                    return -1;
                }
            } else if (key == KEY_DEL) {
                // Handle Backspace for text search (non-composing)
                if (isSearching && !searchQuery.empty()) {
                    popBackUtf8(searchQuery);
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

