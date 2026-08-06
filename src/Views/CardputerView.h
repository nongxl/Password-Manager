#ifndef CARDPUTER_VIEW_H
#define CARDPUTER_VIEW_H

#include <vector>
#include <string>
#include <cstring>
#include <M5Cardputer.h>
#include <States/GlobalState.h>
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
    void initialize() override;
    void setBrightness(uint16_t brightness) override;
    uint8_t getBrightness() override;
    void welcome(uint8_t defaultBrightness=140);
    void topBar(const std::string& title, bool submenu, bool searchBar, bool showBattery = false) override;
    void horizontalSelection(const std::vector<std::string>& options, uint16_t selectedIndex, const std::string& description1="", const std::string& description2="", const std::vector<std::string>& icons={});
    void verticalSelection(
        const std::vector<std::string>& options,
        uint16_t selectedIndex,
        size_t visibleRows = 4,
        const std::vector<std::string>& optionLabels = {},
        const std::vector<std::string>& shortcuts = {},
        bool visibleMention=false
    );
    void value(std::string label, std::string val);
    void subMessage(std::string message, int delayMs);
    void stringPrompt(std::string label, std::string value, bool backButton, size_t minLength);
    void confirmationPrompt(std::string label);
    void debug(const std::string& message) override;
    void drawUsbKeyboardScreen(const std::string& typedText, char lastKey) override;
    void drawVaultIcon(int x = 86, int y = 10, uint16_t color = PRIMARY_COLOR, size_t w=70, size_t h=50);
    void drawFileIcon(int x = 92, int y = 10);
    void drawSettingsIcon(int x = 80, int y = 5);
    void drawSdCardIcon(int x=90, int y=10);
    void drawPlusIcon(int x=120, int y=47, uint16_t color = PRIMARY_COLOR);
    void drawMinusIcon(int x=120, int y=47, uint16_t color = PRIMARY_COLOR);
    void drawLockIcon(int x=120, int y=78, uint16_t color = PRIMARY_COLOR, size_t w=60, size_t h=45);
    void drawCsvImportIcon(int x=90, int y=10);
    void drawKeyboardIcon(int x = 90, int y = 10);
private:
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
};

}

#endif
