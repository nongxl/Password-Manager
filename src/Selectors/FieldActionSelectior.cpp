#include "FieldActionSelector.h"

FieldActionSelector::FieldActionSelector(IView& display, IInput& input, InactivityManager& inactivityManager)
    : display(display), input(input), inactivityManager(inactivityManager) {}

ActionEnum FieldActionSelector::select(const std::string& label, const std::string& value) {
    char key = KEY_NONE;
    inactivityManager.reset();

    display.triggerTransition(1);
    display.topBar(label, true, false);
    display.value(label, value);

    while (true) {        
        inactivityManager.update();

        if (inactivityManager.getVaultIsLocked()) {
            return ActionEnum::None;
        }

        if (display.isAnimating()) {
            display.animateFrame();
        }

        key = input.handler();

        if (key != KEY_NONE) {
            inactivityManager.reset();
        }

        switch (key) {
            case KEY_ESC_CUSTOM:
            case KEY_ARROW_LEFT:
                display.triggerNudge(6.0f, 0.0f);
                display.playQuickFeedback(60);
                return ActionEnum::None;
            case KEY_OK:
                display.triggerPressFeedback();
                display.playQuickFeedback(75);
                return ActionEnum::SendToUsb;
            case 'm':
                display.triggerPressFeedback();
                display.playQuickFeedback(75);
                return ActionEnum::UpdateField;
        }
    }
}
