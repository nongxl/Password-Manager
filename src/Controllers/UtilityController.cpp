#include "UtilityController.h"
#include <Services/I18nService.h>
#include <Services/EntryStore.h>
#include <Services/IME/IME.h>
#include <Views/ThemeStyle.h>
#include <M5Cardputer.h>

UtilityController::UtilityController(IView& display,
                                     IInput& input,
                                     HorizontalSelector& horizontalSelector,
                                     VerticalSelector& verticalSelector,
                                     FieldEditorSelector& fieldEditorSelector,
                                     StringPromptSelector& stringPromptSelector,
                                     ConfirmationSelector& confirmationSelector,
                                     UsbService& usbService,
                                     LedService& ledService,
                                     NvsService& nvsService,
                                     SdService& sdService,
                                     TimeTransformer& timeTransformer)
    : display(display),
      input(input),
      horizontalSelector(horizontalSelector),
      verticalSelector(verticalSelector),
      fieldEditorSelector(fieldEditorSelector),
      stringPromptSelector(stringPromptSelector),
      confirmationSelector(confirmationSelector),
      usbService(usbService),
      ledService(ledService),
      nvsService(nvsService),
      sdService(sdService),
      timeTransformer(timeTransformer) {}

void UtilityController::handleWelcome() {
    auto brightness = globalState.getSelectedScreenBrightness();
    display.triggerTransition(2);
    display.welcome(brightness);
    // Drain any held key first
    while (input.handler() != KEY_NONE) {
        if (display.isAnimating()) display.animateFrame();
    }
    while (true) {
        if (display.isAnimating()) {
            display.animateFrame();
        }
        if (input.handler() != KEY_NONE) {
            break;
        }
    }
    display.setBrightness(brightness);
}

bool UtilityController::handleUsbTyping(std::string sendString) {
    ledService.showLed();
    display.subMessage(I18n::tr("Send to USB"), 0);
    usbService.sendString(sendString);
    ledService.clearLed();
    return true;
}

bool UtilityController::handleKeyboardInitialization() {
    auto selectedKeyboardLayout = globalState.getSelectedKeyboardLayout();
    const uint8_t* finalLayout = KeyboardLayoutMapper::toLayout(selectedKeyboardLayout);
    auto nvsKeyboardLayoutField = globalState.getNvsKeyboardLayout();
    int selectedIndex;

    if (selectedKeyboardLayout.empty()) {
        selectedKeyboardLayout = nvsService.getString(nvsKeyboardLayoutField);
    }

    if (selectedKeyboardLayout.empty()) {
        auto layouts = KeyboardLayoutMapper::getAllLayoutNames();
        selectedIndex = horizontalSelector.select(I18n::tr("Choose Keyboard"), layouts, I18n::tr("Region Layout"), I18n::tr("Press OK to select"));
        if (selectedIndex == -1) {
            return false;
        }
        selectedKeyboardLayout = layouts[selectedIndex];
        nvsService.saveString(nvsKeyboardLayoutField, selectedKeyboardLayout);
        globalState.setSelectedKeyboardLayout(selectedKeyboardLayout);
        finalLayout = KeyboardLayoutMapper::toLayout(selectedKeyboardLayout);
    }
    usbService.setLayout(finalLayout);
    usbService.begin();
    return true;
}

void UtilityController::handleLoadNvs() {
    // Keyboard layout
    std::string savedLayout = nvsService.getString(globalState.getNvsKeyboardLayout());
    if (!savedLayout.empty()) {
        globalState.setSelectedKeyboardLayout(savedLayout);
    }

    // Brightness
    std::string savedBrightness = nvsService.getString(globalState.getNvsScreenBrightness());
    if (!savedBrightness.empty()) {
        uint8_t brightness = std::stoi(savedBrightness);
        globalState.setSelectedScreenBrightness(brightness);
        display.setBrightness(brightness);
    }

    // Screen off
    std::string savedScreenTimeout = nvsService.getString(globalState.getNvsInactivityScreenTimeout());
    if (!savedScreenTimeout.empty()) {
        uint32_t screenTimeout = timeTransformer.toMilliseconds(savedScreenTimeout);
        if (screenTimeout > 0) {
            globalState.setInactivityScreenTimeout(screenTimeout);
        }
    }

    // Vault lock
    std::string savedLockTimeout = nvsService.getString(globalState.getNvsInactivityLockTimeout());
    if (!savedLockTimeout.empty()) {
        uint32_t lockTimeout = timeTransformer.toMilliseconds(savedLockTimeout);
        if (lockTimeout > 0) {
            globalState.setInactivityLockTimeout(lockTimeout);
        }
    }
    // Theme
    std::string savedTheme = nvsService.getString(globalState.getNvsTheme());
    if (!savedTheme.empty()) {
        ThemeEnum t = ThemeEnumMapper::fromKey(savedTheme);
        globalState.setSelectedTheme(t);
        globalState.setThemePrimaryColor(views::ThemeStyle::getPalette(t).primary);
    } else {
        ThemeEnum t = globalState.getSelectedTheme();
        globalState.setThemePrimaryColor(views::ThemeStyle::getPalette(t).primary);
    }

    // Language
    std::string savedLanguage = nvsService.getString(globalState.getNvsLanguage());
    if (!savedLanguage.empty()) {
        globalState.setSelectedLanguage(savedLanguage);
    }
}

bool UtilityController::handleGeneralSettings() {
    std::vector<std::string> timeLabels = timeTransformer.getAllTimeLabels();
    std::vector<uint32_t> timeValues = timeTransformer.getAllTimeValues();
    std::vector<std::string> brightnessValues = {"20", "60", "100", "140", "160", "200", "240"};
    std::vector<ThemeEnum> themes = ThemeEnumMapper::getAllThemes();
    std::vector<std::string> languageOptions = {"English", "Chinese"};
    auto layouts = KeyboardLayoutMapper::getAllLayoutNames();

    auto buildSettingLabels = []() {
        return std::vector<std::string>{
            I18n::tr(" Keyboard "), I18n::tr("Brightness"), I18n::tr("Theme"),
            I18n::tr(" Language "), I18n::tr("Screen off"), I18n::tr("Vault lock"),
            I18n::tr("  About   ")
        };
    };
    std::vector<std::string> settingLabels = buildSettingLabels();

    // Current indices
    int layoutIdx = 2;
    for (size_t i = 0; i < layouts.size(); ++i) {
        if (layouts[i] == globalState.getSelectedKeyboardLayout()) { layoutIdx = i; break; }
    }

    int brightnessIdx = 3;
    std::string curBrStr = std::to_string(globalState.getSelectedScreenBrightness());
    for (size_t i = 0; i < brightnessValues.size(); ++i) {
        if (brightnessValues[i] == curBrStr) { brightnessIdx = i; break; }
    }

    int themeIdx = 0;
    ThemeEnum curTheme = globalState.getSelectedTheme();
    for (size_t i = 0; i < themes.size(); ++i) {
        if (themes[i] == curTheme) { themeIdx = i; break; }
    }

    int langIdx = 0;
    std::string curLang = globalState.getSelectedLanguage();
    for (size_t i = 0; i < languageOptions.size(); ++i) {
        if (languageOptions[i] == curLang) { langIdx = i; break; }
    }

    int screenOffIdx = 0;
    uint32_t curScreenOff = globalState.getInactivityScreenTimeout();
    for (size_t i = 0; i < timeValues.size(); ++i) {
        if (timeValues[i] == curScreenOff) { screenOffIdx = i; break; }
    }

    int lockCloseIdx = 0;
    uint32_t curLockClose = globalState.getInactivityLockTimeout();
    for (size_t i = 0; i < timeValues.size(); ++i) {
        if (timeValues[i] == curLockClose) { lockCloseIdx = i; break; }
    }

    int selectedRow = 0;
    int lastRenderRow = -1;
    std::string lastRenderValues;

    display.triggerTransition(1);

    while (true) {
        std::vector<std::string> currentValues = {
            layouts[layoutIdx],
            brightnessValues[brightnessIdx],
            I18n::tr(ThemeEnumMapper::toDisplayNameKey(themes[themeIdx])),
            languageOptions[langIdx],
            timeLabels[screenOffIdx],
            timeLabels[lockCloseIdx] + " ",
            ""
        };

        std::string concatValues;
        for (const auto& v : currentValues) concatValues += v + "|";

        if (lastRenderRow != selectedRow || lastRenderValues != concatValues) {
            display.topBar(I18n::tr("Settings"), true, false, true);
            display.verticalSelection(currentValues, selectedRow, 4, settingLabels, {}, false);
            lastRenderRow = selectedRow;
            lastRenderValues = concatValues;
        } else if (display.isAnimating()) {
            display.animateFrame();
        }

        char key = input.handler();

        if (key == KEY_ARROW_UP) {
            if (selectedRow == 0) display.triggerBoundaryBump(-1);
            selectedRow = (selectedRow > 0) ? selectedRow - 1 : (int)settingLabels.size() - 1;
        } else if (key == KEY_ARROW_DOWN) {
            if (selectedRow == (int)settingLabels.size() - 1) display.triggerBoundaryBump(1);
            selectedRow = (selectedRow < (int)settingLabels.size() - 1) ? selectedRow + 1 : 0;
        } else if (key == KEY_ESC_CUSTOM) {
            display.triggerNudge(6.0f, 0.0f);
            display.playQuickFeedback(60);
            return false;
        } else if (key == KEY_ARROW_LEFT || key == KEY_ARROW_RIGHT) {
            int dir = (key == KEY_ARROW_RIGHT) ? 1 : -1;
            display.triggerNudge(static_cast<float>(dir) * 5.0f, 0.0f);
            
            if (selectedRow == 0) { // Keyboard
                layoutIdx = (layoutIdx + dir + (int)layouts.size()) % (int)layouts.size();
                globalState.setSelectedKeyboardLayout(layouts[layoutIdx]);
                nvsService.saveString(globalState.getNvsKeyboardLayout(), layouts[layoutIdx]);
                const uint8_t* finalLayout = KeyboardLayoutMapper::toLayout(layouts[layoutIdx]);
                usbService.setLayout(finalLayout);

            } else if (selectedRow == 1) { // Brightness
                brightnessIdx = (brightnessIdx + dir + (int)brightnessValues.size()) % (int)brightnessValues.size();
                uint8_t br = std::stoi(brightnessValues[brightnessIdx]);
                globalState.setSelectedScreenBrightness(br);
                nvsService.saveString(globalState.getNvsScreenBrightness(), brightnessValues[brightnessIdx]);
                display.setBrightness(br);

            } else if (selectedRow == 2) { // Theme
                themeIdx = (themeIdx + dir + (int)themes.size()) % (int)themes.size();
                ThemeEnum chosenTheme = themes[themeIdx];
                globalState.setSelectedTheme(chosenTheme);
                globalState.setThemePrimaryColor(views::ThemeStyle::getPalette(chosenTheme).primary);
                nvsService.saveString(globalState.getNvsTheme(), ThemeEnumMapper::toKey(chosenTheme));

            } else if (selectedRow == 3) { // Language
                langIdx = (langIdx + dir + (int)languageOptions.size()) % (int)languageOptions.size();
                globalState.setSelectedLanguage(languageOptions[langIdx]);
                nvsService.saveString(globalState.getNvsLanguage(), languageOptions[langIdx]);
                settingLabels = buildSettingLabels();

            } else if (selectedRow == 4) { // Screen off
                screenOffIdx = (screenOffIdx + dir + (int)timeValues.size()) % (int)timeValues.size();
                globalState.setInactivityScreenTimeout(timeValues[screenOffIdx]);
                nvsService.saveString(globalState.getNvsInactivityScreenTimeout(), timeLabels[screenOffIdx]);

            } else if (selectedRow == 5) { // Vault lock
                lockCloseIdx = (lockCloseIdx + dir + (int)timeValues.size()) % (int)timeValues.size();
                globalState.setInactivityLockTimeout(timeValues[lockCloseIdx]);
                nvsService.saveString(globalState.getNvsInactivityLockTimeout(), timeLabels[lockCloseIdx]);
            } else if (selectedRow == 6) { // About
                // Pressing left/right doesn't do anything for about, wait for OK?
                // Wait, the setting menu handles left/right for changing values.
                // For "About", we should trigger it when it's selected. 
                // But the loop doesn't handle OK (KEY_ENTER_CUSTOM) here, it just handles arrows.
                // Ah, we need to check if key == KEY_ENTER_CUSTOM!
            }
        } else if (key == KEY_OK) {
            if (selectedRow == 6) {
                handleWelcome();
                lastRenderRow = -1; // force re-render
            }
        }
    }
}

void UtilityController::handleInactivity() {
    ledService.showLed();
    input.waitPress();
    ledService.clearLed();
    display.setBrightness(globalState.getSelectedScreenBrightness());
    EntryStore::getInstance().clear();
    globalState.clearLoadedVaultPassword();
    if (!globalState.getLoadedVaultPath().empty()) {
        display.topBar(I18n::tr("Inactivity"), false, false);
        display.subMessage(I18n::tr("Vault has been locked"), 3000);
        globalState.setLoadedVaultPath("");
        globalState.setLoadedVaultIsNvs(false);
        globalState.setVaultIsLocked(false);
    }
}

static void popBackUtf8(std::string& str) {
    if (str.empty()) return;
    do {
        str.pop_back();
    } while (!str.empty() && ((str.back() & 0xC0) == 0x80));
}

void UtilityController::handleUsbKeyboard() {
    IME& ime = IME::getInstance();
    ime.begin();
    ime.setActive(false);

    std::string typedText = "";
    char lastKey = 0;

    // Initialize USB Keyboard Service
    usbService.begin();

    // Clear previous screen inputs & state
    M5Cardputer.update();

    display.triggerTransition(1);
    display.drawUsbKeyboardScreen(typedText, lastKey);
    bool needsRedraw = false;

    while (true) {
        if (needsRedraw) {
            display.drawUsbKeyboardScreen(typedText, lastKey);
            needsRedraw = false;
        } else if (display.isAnimating()) {
            display.animateFrame();
        }

        char key = input.handler();

        // If keyboard state changed, redraw to refresh the real-time keys state on screen
        if (M5Cardputer.Keyboard.isChange()) {
            needsRedraw = true;
        }

        if (key == KEY_NONE) {
            continue;
        }

        lastKey = key;
        needsRedraw = true;

        // Press keyboard physical ESC key (ASCII 27) or side BtnA (GO button) to exit
        if (key == 27 || key == KEY_ESC_CUSTOM) {
            display.triggerNudge(6.0f, 0.0f);
            display.playQuickFeedback(60);
            break;
        }

        // Toggle input method (Ctrl key press)
        if (key == KEY_IME_TOGGLE) {
            ime.toggle();
            continue;
        }

        // 1. Local IME (Pinyin) processing for device screen preview only
        bool imeTook = false;
        String outString = "";
        if (ime.active()) {
            imeTook = ime.handleKey(key, outString);
            if (outString.length() > 0) {
                // Only append to device screen preview, DO NOT send UTF-8 hanzi bytes to USB
                typedText += outString.c_str();
            }
        }

        // 2. Backspace deletion handling
        if (key == KEY_DEL) {
            if (ime.active() && ime.composing()) {
                String committed;
                ime.handleKey(key, committed); // update local composition list
            } else {
                if (!typedText.empty()) {
                    popBackUtf8(typedText);
                }
            }
            // Unconditionally forward backspace to host PC to make delete work infinitely!
            usbService.sendString("\b");
            continue;
        }

        // 3. Regular ASCII characters forwarding to host PC
        if (key >= 32 && key <= 126) {
            std::string s(1, key);
            
            // If English or IME didn't consume it for composition, append to local preview
            if (!imeTook) {
                typedText += s;
            }
            
            // Forward ASCII character to host PC (which invokes the host PC's IME to type Chinese)
            usbService.sendString(s);
        }
    }
}
