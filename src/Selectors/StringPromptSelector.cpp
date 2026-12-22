#include "StringPromptSelector.h"
#include "Services/IME/IME.h"
#include <M5Cardputer.h>

// Safe UTF-8 backspace to prevent text corruption in Chinese characters
static void popBackUtf8(std::string& str) {
    if (str.empty()) return;
    while (!str.empty() && ((static_cast<unsigned char>(str.back()) & 0xC0) == 0x80)) {
        str.pop_back();
    }
    if (!str.empty()) {
        str.pop_back();
    }
}

StringPromptSelector::StringPromptSelector(IView& display, IInput& input)
    : display(display), input(input) {}

std::string StringPromptSelector::select(
    const std::string& title, 
    const std::string& label, 
    const std::string& value, 
    bool backButton, 
    bool maxInput, 
    bool isalnumOnly, 
    size_t minLength, 
    bool autoDelete
) {
    std::string output = value;
    char key = KEY_NONE;
    size_t limit = getMaxInputLimit(maxInput);

    // Initialize IME and ensure it is inactive by default (especially for password screens)
    IME& ime = IME::getInstance();
    ime.begin();
    ime.setActive(false);

    display.triggerTransition(2);
    display.topBar(title, false, false);
    display.stringPrompt(label, output, backButton, minLength);

    while (true) {
        if (display.isAnimating()) {
            display.animateFrame();
        }
        key = input.handler();
        if (key != KEY_NONE) {
            Serial.printf("[Selector] Key received: 0x%02X (%d)\n", key, key);
        }

        if (M5Cardputer.Keyboard.isChange()) {
            display.stringPrompt(label, output, backButton, minLength);
        }

        if (key != KEY_NONE) {
            // 1. Toggle IME if Ctrl key is pressed
            if (key == KEY_IME_TOGGLE) {
                ime.toggle();
                display.stringPrompt(label, output, backButton, minLength);
                continue;
            }

            // 2. Let IME handle the key if it is active
            if (ime.active()) {
                String committed;
                bool took = ime.handleKey(key, committed);
                if (took) {
                    if (committed.length() > 0) {
                        if (output.size() + committed.length() < limit) {
                            output += committed.c_str();
                            autoDelete = false;
                        }
                    }
                    display.stringPrompt(label, output, backButton, minLength);
                    continue;
                }
            }

            // 3. Exit without saving if ESC (BtnA) is pressed
            if (key == KEY_ESC_CUSTOM) {
                ime.setActive(false);
                return value;
            }

            // 4. Fallback standard input handling
            if (key == KEY_OK) {
                if (output.length() >= minLength) {
                    display.triggerPressFeedback();
                    display.playQuickFeedback(75);
                    break; // confirm if minLength
                } else {
                    display.triggerErrorShake();
                    continue;
                }
            }
            if (key == KEY_ARROW_LEFT && backButton) {
                ime.setActive(false);
                display.triggerNudge(-6.0f, 0.0f);
                display.playQuickFeedback(60);
                return ""; // return
            }
            if (key == KEY_DEL && !output.empty()) {
                if (autoDelete) {
                    output = "";
                    autoDelete = false;
                } else {
                    popBackUtf8(output);
                }
            }
            else if ((isalnumOnly ? std::isalnum(key) : std::isprint(key)) && output.size() < limit) {
                output += key;
                autoDelete = false;
            }

            display.stringPrompt(label, output, backButton, minLength);  
        }
        delay(5);
    }

    ime.setActive(false);
    return output;
}

size_t StringPromptSelector::getMaxInputLimit(bool password) const {
    return password ? globalState.getMaxInputCharPasswordCount() : globalState.getMaxInputCharCount();
}
