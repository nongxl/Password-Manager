#include "ConfirmationSelector.h"

ConfirmationSelector::ConfirmationSelector(IView& display, IInput& input)
    : display(display), input(input) {}

bool ConfirmationSelector::select(const std::string& title, const std::string& description) {
    char key = KEY_NONE;
    display.triggerTransition(2);
    display.topBar(title, false, false);
    display.confirmationPrompt(description);
    while (true) {
        if (display.isAnimating()) {
            display.animateFrame();
        }
        key = input.handler();
        if (key == KEY_OK) {
            display.triggerPressFeedback();
            display.playQuickFeedback(75);
            return true;
        }
        if (key == KEY_ESC_CUSTOM || key == KEY_ARROW_LEFT) {
            display.triggerNudge(-6.0f, 0.0f);
            display.playQuickFeedback(60);
            return false;
        }
    }
}
