#ifndef IVIEW_H
#define IVIEW_H

#include <vector>
#include <string>
#include <cstdint>

struct RecordingItem;

struct RecorderViewModel {
    enum class State : uint8_t {
        Idle = 0,
        Playing,
        PlayPaused,
        Recording,
        RecPaused
    };

    const std::vector<RecordingItem>* items = nullptr;
    size_t selectedIndex = 0;
    size_t activeIndex = 0;
    State state = State::Idle;
    uint32_t currentMs = 0;
    uint32_t totalMs = 0;
    uint8_t vuLevel = 0;
    const int8_t* wavePoints = nullptr;
    size_t wavePointCount = 0;
    const uint8_t* spectrumBands = nullptr;
    const uint8_t* spectrumPeaks = nullptr;
    size_t spectrumCount = 0;
    const uint8_t* overviewWave = nullptr;
    size_t overviewCount = 0;
    bool blinkOn = true;
};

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
    virtual void setAudioStatusIcon(uint8_t status, bool blinkOn = true) {}
    virtual void drawRecorderScreen(const RecorderViewModel& vm) {}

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
