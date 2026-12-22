#ifndef CARDPUTER_VIEW_H
#define CARDPUTER_VIEW_H

#include <vector>
#include <string>
#include <cstring>
#include <M5Cardputer.h>
#include <States/GlobalState.h>
#include <Animations/LiltAnim.h>
#include <Views/ThemeStyle.h>
#include "IView.h"

// SIZING
#define DEFAULT_MARGIN 5
#define DEFAULT_ROUND_RECT 5
#define TOP_BAR_HEIGHT 30

// PALETTE
#define BACKGROUND_COLOR TFT_BLACK
#define PRIMARY_COLOR (GlobalState::getInstance().getThemePrimaryColor())
#define RECT_COLOR_DARK 0x0841
#define RECT_COLOR_LIGHT 0xd69a
#define TEXT_COLOR 0xef7d

// TEXT SIZE
#define TEXT_BIG 2
#define TEXT_LARGE 1.0
#define TEXT_WIDE 1.0
#define TEXT_MEDIUM_LARGE 1.0
#define TEXT_MEDIUM 1.0
#define TEXT_SMALL 1.0
#define TEXT_TINY 1.0

namespace views {

class CardputerView : public IView {
public:
    CardputerView();

    void initialize() override;
    void setBrightness(uint16_t brightness) override;
    uint8_t getBrightness() override;
    void welcome(uint8_t defaultBrightness=140) override;
    void topBar(const std::string& title, bool submenu, bool searchBar, bool showBattery = false) override;
    void horizontalSelection(const std::vector<std::string>& options, uint16_t selectedIndex, const std::string& description1="", const std::string& description2="", const std::vector<std::string>& icons={}) override;
    void verticalSelection(
        const std::vector<std::string>& options,
        uint16_t selectedIndex,
        size_t visibleRows = 4,
        const std::vector<std::string>& optionLabels = {},
        const std::vector<std::string>& shortcuts = {},
        bool visibleMention=false
    ) override;
    void value(std::string label, std::string val) override;
    void subMessage(std::string message, int delayMs) override;
    void stringPrompt(std::string label, std::string value, bool backButton, size_t minLength) override;
    void confirmationPrompt(std::string label) override;
    void debug(const std::string& message) override;
    void drawUsbKeyboardScreen(const std::string& typedText, char lastKey) override;
    void setAudioStatusIcon(uint8_t status, bool blinkOn = true) override;
    void drawRecorderScreen(const RecorderViewModel& vm) override;

    // lilt animation overrides
    bool isAnimating() const override;
    void animateFrame() override;
    void triggerTransition(int direction) override;
    void triggerPressFeedback() override;
    void triggerNudge(float dx, float dy = 0.0f) override;
    void triggerBoundaryBump(int dir) override;
    void triggerErrorShake() override;
    void playQuickFeedback(uint16_t durationMs = 90) override;

    void drawVaultIcon(int x = 86, int y = 10, uint16_t color = PRIMARY_COLOR, size_t w=70, size_t h=50);
    void drawNvsIcon(int x = 86, int y = 10, uint16_t color = PRIMARY_COLOR, size_t w=68, size_t h=52);
    void drawFileIcon(int x = 92, int y = 10);
    void drawSettingsIcon(int x = 80, int y = 5);
    void drawSdCardIcon(int x=90, int y=10);
    void drawPlusIcon(int x=120, int y=47, uint16_t color = PRIMARY_COLOR);
    void drawMinusIcon(int x=120, int y=47, uint16_t color = PRIMARY_COLOR);
    void drawLockIcon(int x=120, int y=78, uint16_t color = PRIMARY_COLOR, size_t w=60, size_t h=45);
    void drawCsvImportIcon(int x=90, int y=10);
    void drawKeyboardIcon(int x = 90, int y = 10);

private:
    enum class ActiveScreen : uint8_t {
        None = 0,
        Welcome,
        HorizontalIcons,
        HorizontalNoIcons,
        VerticalSimple,
        VerticalDetailed,
        Value,
        SubMessage,
        StringPrompt,
        Confirmation,
        UsbKeyboard
    };

    enum class SubMsgKind : uint8_t {
        Neutral = 0,
        Loading,
        Success,
        Error
    };

    struct TopBarCache {
        bool valid = false;
        std::string title;
        bool submenu = false;
        bool searchBar = false;
        bool showBattery = false;
    };

    struct HorizontalCache {
        std::vector<std::string> options;
        uint16_t selectedIndex = 0;
        uint16_t prevSelectedIndex = 0;
        bool hasExiting = false;
        int slideDir = 0;
        std::string description1;
        std::string description2;
        std::vector<std::string> icons;
    };

    struct VerticalCache {
        std::vector<std::string> options;
        uint16_t selectedIndex = 0;
        size_t visibleRows = 4;
        std::vector<std::string> optionLabels;
        std::vector<std::string> shortcuts;
        bool visibleMention = false;
        size_t scrollTop = 0;
    };

    struct ValueCache {
        std::string label;
        std::string val;
    };

    struct SubMsgCache {
        std::string message;
        SubMsgKind kind = SubMsgKind::Neutral;
    };

    struct StringPromptCache {
        std::string label;
        std::string value;
        bool backButton = false;
        size_t minLength = 0;
    };

    struct ConfirmationCache {
        std::string label;
    };

    struct UsbKeyboardCache {
        std::string typedText;
        char lastKey = 0;
    };

    int getFilteredBatteryLevel();
    static M5GFX* Display; // Variable statique pour l'affichage
    static M5Canvas Canvas; // Offscreen canvas for double-buffering
    void pushCanvas();
    void drawRect(bool selected, uint8_t margin, uint16_t startY, uint16_t sizeX, uint16_t sizeY, uint16_t stepY);
    void drawSubMenuReturn(uint8_t x, uint8_t y);
    void drawSearchIcon(int x, int y, int size, uint16_t color);
    void clearMainView(uint8_t offsetY = 0);
    void clearTopBar();
    int getCenterOffset(const std::string& text, int screenWidth=240);
    std::string truncateString(const std::string& input, size_t maxLength);
    std::vector<std::string> splitUtf8(const std::string& input);
    std::string truncateStringToWidth(const std::string& input, int maxWidth);
    std::string scrollStringToWidth(const std::string& input, int maxWidth, int scrollOffset);
    void adjustTextSizeToFit(const std::string& text, uint16_t maxWidth, float textSize);

    // Internal renderers driven by cached state + lilt animations
    void renderFrame(bool push);
    void renderTopBar();
    void renderWelcome();
    void renderHorizontalWithIcons();
    void renderHorizontalWithoutIcons();
    void renderVerticalSimple();
    void renderVerticalDetailed();
    void renderValue();
    void renderSubMessage();
    void renderStringPrompt();
    void renderConfirmation();
    void renderUsbKeyboard();
    void renderImeOverlay(int baseY, int candStartX, int candStepX, int candOffsetY);
    void drawAnimatedCursor();
    void stepClockAndAnimations();

    void drawHorizontalIconByName(const std::string& name, int ox, int sy);
    ThemeIconKind resolveIconKind(const std::string& name);
    void drawHorizontalCard(ThemeEnum theme, const std::string& name, int index, int total, int cardX, int cardY, int cardW, int cardH, bool isCenter);
    void horizontalSelectionWithIcons(
        const std::vector<std::string>& options,
        uint16_t selectedIndex,
        const std::vector<std::string>& icons);
    void horizontalSelectionWithoutIcons(
        const std::vector<std::string>& options,
        uint16_t selectedIndex,
        const std::string& description1,
        const std::string& description2);
    void verticalSelectionSimple(
        const std::vector<std::string>& options,
        uint16_t selectedIndex,
        size_t visibleRows = 4
    );
    void verticalSelectionWithLabelsAndShortcuts(
        const std::vector<std::string>& options,
        uint16_t selectedIndex,
        size_t visibleRows = 4,
        const std::vector<std::string>& optionLabels = {},
        const std::vector<std::string>& shortcuts = {},
        bool visibleMention=false
    );

    ActiveScreen activeScreen_ = ActiveScreen::None;
    TopBarCache topBarCache_;
    HorizontalCache horizCache_;
    VerticalCache vertCache_;
    ValueCache valueCache_;
    SubMsgCache subMsgCache_;
    StringPromptCache promptCache_;
    ConfirmationCache confirmCache_;
    UsbKeyboardCache usbKbCache_;

    // lilt animation primitives
    static constexpr size_t MAX_WAVE_ROWS = 6;
    lilt::Value screenOffsetX_;
    lilt::Value screenOffsetY_;
    lilt::Value topBarTitleX_;
    lilt::Value imeBadgePop_;
    lilt::Value cardOffsetX_;
    lilt::Value errorShakeX_;
    lilt::Value imeSheetY_;
    lilt::Value rowOffsets_[MAX_WAVE_ROWS];
    lilt::Spring waveSprings_[MAX_WAVE_ROWS];
    lilt::Value scrollThumbY_;
    lilt::Value scrollThumbH_;
    lilt::Value chipIndicatorX_;
    lilt::Value okFillProgress_;
    lilt::Value subMsgResult_;
    lilt::Cursor cursor_;
    lilt::Marquee marquee_;

    uint32_t lastFrameMs_ = 0;
    float continuousTimer_ = 0.0f;
    bool prevImeActive_ = false;
    bool prevImeComposing_ = false;
    int prevHorizIndex_ = -1;
    int prevVertIndex_ = -1;
    size_t prevVertCount_ = 0;
    std::string prevVertSelectedText_;
    std::string prevPromptValue_;
    std::string prevUsbTypedText_;
    AudioStatusIcon audioStatusIcon_ = AudioStatusIcon::None;
    bool audioStatusBlinkOn_ = true;
};

}

#endif
