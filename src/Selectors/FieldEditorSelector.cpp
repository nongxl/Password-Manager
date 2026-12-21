#include "FieldEditorSelector.h"

FieldEditorSelector::FieldEditorSelector(IView& display, IInput& input)
    : display(display), input(input) {}

std::vector<std::string> FieldEditorSelector::select(const std::vector<std::string>& fieldNames, 
                                                     const std::vector<std::string>& fieldValues, 
                                                     const std::string& title) {

    int currentIndex = 0;
    std::vector<std::string> editableFields = fieldValues;
    bool dirty = true;

    display.triggerTransition(1);
    display.topBar(title.empty() ? "Edit Fields:" : title, false, false);

    while (true) {
        if (dirty) {
            std::vector<std::string> displayLines;
            for (size_t i = 0; i < editableFields.size(); ++i) {
                std::string line = (i == currentIndex ? "> " : "  ");
                line += fieldNames[i] + ": " + editableFields[i];
                displayLines.push_back(line);
            }
            display.topBar(title.empty() ? "Edit Fields:" : title, false, false);
            display.verticalSelection(displayLines, currentIndex);
            dirty = false;
        } else if (display.isAnimating()) {
            display.animateFrame();
        }

        char key = input.handler();

        switch (key) {
            case KEY_ARROW_UP:
                if (currentIndex == 0) display.triggerBoundaryBump(-1);
                currentIndex = (currentIndex > 0) ? currentIndex - 1 : editableFields.size() - 1;
                dirty = true;
                break;

            case KEY_ARROW_DOWN:
                if (currentIndex == (int)editableFields.size() - 1) display.triggerBoundaryBump(1);
                currentIndex = (currentIndex < (int)editableFields.size() - 1) ? currentIndex + 1 : 0;
                dirty = true;
                break;

            case KEY_OK:
            case KEY_RETURN_CUSTOM:
                display.triggerPressFeedback();
                display.playQuickFeedback(75);
                return editableFields;

            case KEY_DEL:
                editableFields[currentIndex] = processUserInput(editableFields[currentIndex], key);
                dirty = true;
                break;

            default: // add char input
                if (std::isalnum(key) || std::ispunct(key)) {
                    editableFields[currentIndex] = processUserInput(editableFields[currentIndex], key);
                    dirty = true;
                }
                break;
        }
    }
}

std::string FieldEditorSelector::processUserInput(const std::string& currentValue, char key) {
    std::string updatedValue = currentValue;
    if (key == KEY_DEL && !updatedValue.empty()) {
        updatedValue.pop_back();
    } else if (std::isalnum(key) || std::ispunct(key)) {
        updatedValue += key;
    }
    return updatedValue;
}
