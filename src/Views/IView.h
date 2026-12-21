#ifndef IVIEW_H
#define IVIEW_H

#include <vector>
#include <string>
#include <cstdint>

class IView {
public:
    virtual ~IView() = default;

    virtual void initialize() = 0;
    virtual void welcome(uint8_t defaultBrightness=100) = 0;
    virtual void setBrightness(uint16_t brightness) = 0;
    virtual uint8_t getBrightness() = 0;
    virtual void topBar(const std::string& title, bool submenu, bool searchBar, bool showBattery = false) = 0;
    virtual void horizontalSelection(const std::vector<std::string>& options, uint16_t selectedIndex, const std::string& description1="", const std::string& description2="", const std::vector<std::string>& icons={}) = 0;
    virtual void verticalSelection(const std::vector<std::string>& options, uint16_t selectedIndex, size_t visibleRows = 4, const std::vector<std::string>& optionLabels = {}, const std::vector<std::string>& shortcuts = {}, bool visibleMention=false) = 0;
    virtual void value(std::string label, std::string val) = 0; 
    virtual void subMessage(std::string message, int delayMs) = 0;
    virtual void stringPrompt(std::string label, std::string value, bool backButton, size_t minLength) = 0;
    virtual void confirmationPrompt(std::string label) = 0;
    virtual void debug(const std::string& message) = 0;
    virtual void drawUsbKeyboardScreen(const std::string& typedText, char lastKey) = 0;

    // Optional lilt animation hooks with safe no-op defaults for mocks/tests
    virtual bool isAnimating() const { return false; }
    virtual void animateFrame() {}
    virtual void triggerTransition(int direction) {}
    virtual void triggerPressFeedback() {}
    virtual void triggerNudge(float dx, float dy = 0.0f) {}
    virtual void triggerBoundaryBump(int dir) {}
    virtual void triggerErrorShake() {}
    virtual void playQuickFeedback(uint16_t durationMs = 90) {}
};

#endif
