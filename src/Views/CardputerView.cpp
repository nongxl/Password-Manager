#include "CardputerView.h"
#include <Services/I18nService.h>
#include "Services/IME/IME.h"

namespace views {

M5GFX* CardputerView::Display = nullptr;
M5Canvas CardputerView::Canvas;

void CardputerView::initialize() {
    Display = &M5Cardputer.Display;
    Display->setRotation(1);
    Display->fillScreen(BACKGROUND_COLOR);

    Canvas.createSprite(240, 135);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.setTextDatum(middle_center);
    Canvas.setFont(&fonts::efontCN_14);
}

void CardputerView::pushCanvas() {
    Canvas.pushSprite(Display, 0, 0);
}

void CardputerView::welcome(uint8_t defaultBrightness) {
    Canvas.fillScreen(BACKGROUND_COLOR);

    // Box frame for about
    Canvas.drawRoundRect(10, 10, Canvas.width() - 20, Canvas.height() - 20, DEFAULT_ROUND_RECT, PRIMARY_COLOR);

    std::string title = "Password Manager";
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.setTextSize(2);
    Canvas.setCursor(getCenterOffset(title), 25);
    Canvas.printf(title.c_str());

    Canvas.setTextSize(1.2);
    Canvas.setTextColor(PRIMARY_COLOR);
    
    // Reformatted info in the center
    std::string text1 = "Original: geo-tp";
    Canvas.setCursor(getCenterOffset(text1), 50);
    Canvas.printf(text1.c_str());
    
    std::string text2 = "Fork: nongxl";
    Canvas.setCursor(getCenterOffset(text2), 65);
    Canvas.printf(text2.c_str());

    std::string text3 = "Version 1.0";
    Canvas.setCursor(getCenterOffset(text3), 85);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.printf(text3.c_str());

    // Press any key to return
    Canvas.setTextColor(PRIMARY_COLOR);
    std::string text4 = I18n::tr("Press any key");
    Canvas.setCursor(getCenterOffset(text4), 110);
    Canvas.setTextSize(1.4);
    Canvas.printf(text4.c_str());

    setBrightness(defaultBrightness);
    pushCanvas();
}

void CardputerView::topBar(const std::string& title, bool submenu, bool searchBar, bool showBattery) {
    uint8_t marginX = 4;
    uint8_t marginY = 14;
    int offsetX; // for text align
    size_t limiter; // char limitation
    float sizeText; // pixels offset depending on text size

    clearTopBar();
    Canvas.setTextSize(TEXT_MEDIUM);

    if (submenu) {
        drawSubMenuReturn(marginX+3, marginY); // for return <
        limiter = 20; // limit string size
    } else {
        limiter = 16;
    }
    
    if (searchBar) {
        Canvas.setTextColor(TEXT_COLOR);

        int maxWidth = Canvas.width() - 80; // reserve space for search icon and left status indicator
        std::string searchQuery = title.empty() ? I18n::tr("Type to search") : truncateStringToWidth(title, maxWidth);
        drawSearchIcon(Canvas.width() - 20, marginY-2, 10, PRIMARY_COLOR);
        
        int textWidth = Canvas.textWidth(searchQuery.c_str());
        offsetX = (Canvas.width() - textWidth) / 2;
        
        // Ensure leftmost visual alignment stays clear of screen physical border
        if (offsetX < 36) {
            offsetX = 36;
        }

        Canvas.setCursor(offsetX, marginY);
        Canvas.printf(searchQuery.c_str());

        // Draw IME status indicator (e.g., [拼] or [EN]) tight to the left of the query text
        IME& ime = IME::getInstance();
        int indicatorX = offsetX - 28;
        int indicatorY = marginY;
        Canvas.setTextSize(TEXT_MEDIUM);
        if (ime.active()) {
            Canvas.setTextColor(PRIMARY_COLOR);
            const char* indicator = (ime.scheme() == IME::WUBI) ? "[五]" : 
                                   (ime.scheme() == IME::PINYIN) ? "[拼]" : "[双]";
            Canvas.drawString(indicator, indicatorX, indicatorY);
        } else {
            Canvas.setTextColor(0x7BEF); // Gray color
            Canvas.drawString("[EN]", indicatorX, indicatorY);
        }
    } else {
        Canvas.setTextColor(TEXT_COLOR);
        Canvas.setTextSize(TEXT_WIDE);
        
        int maxWidth = submenu ? 190 : 220;
        if (showBattery) {
            maxWidth = submenu ? 150 : 180;
        }

        std::string truncatedTitle = truncateStringToWidth(title, maxWidth);
        int textWidth = Canvas.textWidth(truncatedTitle.c_str());
        offsetX = (Canvas.width() - textWidth) / 2;

        if (showBattery && (offsetX + textWidth > 204)) {
            offsetX = 204 - textWidth;
        }
        if (submenu && offsetX < 25) {
            offsetX = 25; // Don't overlap with '<'
        }
        Canvas.setCursor(offsetX, marginY);
        Canvas.printf(truncatedTitle.c_str());
    }

    if (showBattery) {
        int batteryWidth = 24;
        int batteryHeight = 11;
        int bx = Canvas.width() - 5 - batteryWidth - 2; // 209
        int by = (TOP_BAR_HEIGHT - batteryHeight) / 2; // 9
        
        int level = getFilteredBatteryLevel();
        
        uint16_t color;
        if (level >= 60) {
            color = 0x2E64; // 柔和绿 (与 TFT_GREEN = 0x07E0 类似但更柔和)
        } else if (level >= 20) {
            color = 0xFDE0; // 黄色
        } else {
            color = 0xF800; // 红色
        }
        
        // 绘制电池外框
        Canvas.drawRoundRect(bx, by, batteryWidth, batteryHeight, 1, color);
        // 绘制电池正极
        Canvas.fillRoundRect(bx + batteryWidth, by + 3, 2, batteryHeight - 6, 1, color);
        
        // 绘制电量数字
        Canvas.setTextColor(color);
        Canvas.setFont(&fonts::Font0); // 切换为LovyanGFX原生的ASCII 8px字体
        Canvas.setTextSize(1.0); 
        char valStr[8];
        snprintf(valStr, sizeof(valStr), "%d", level);
        int tw = Canvas.textWidth(valStr);
        int tx = bx + (batteryWidth - tw) / 2;
        int ty = by + 5; // 8px高字体在11px高外框中居中定位
        Canvas.setCursor(tx, ty);
        Canvas.printf(valStr);
        Canvas.setFont(&fonts::efontCN_14); // 恢复中文字体
    }
}

void CardputerView::horizontalSelection(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    const std::string& description1,
    const std::string& description2,
    const std::vector<std::string>& icons) {

    if (icons.empty()) {
        horizontalSelectionWithoutIcons(options, selectedIndex, description1, description2);
    } else {
        horizontalSelectionWithIcons(options, selectedIndex, icons);
    }
}

void CardputerView::horizontalSelectionWithIcons(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    const std::vector<std::string>& icons) {

    // Clear
    clearMainView(5);

    // Icon
    if (options[selectedIndex] == I18n::tr("Create Vault")) {
        drawFileIcon();
    } else if (options[selectedIndex] == I18n::tr("Open Vault")) {
        drawVaultIcon();
    } else if (options[selectedIndex] == I18n::tr("SD Vault")) {
        drawSdCardIcon();
    } else if (options[selectedIndex] == I18n::tr("Import CSV")) {
        drawCsvImportIcon();
    } else if (options[selectedIndex] == I18n::tr("Keyboard")) {
        drawKeyboardIcon();
    } else if (options[selectedIndex] == I18n::tr("Settings")) {
        drawSettingsIcon();
    } else if (options[selectedIndex] == I18n::tr("New Password")) {
        drawPlusIcon();
    } else if (options[selectedIndex] == I18n::tr("Del Password")) {
        drawMinusIcon();
    } else if (options[selectedIndex] == I18n::tr("My Passwords")) {
        drawLockIcon();
    }

    // Name box
    Canvas.fillRoundRect(38, 93, Canvas.width() - 77, 35, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
    Canvas.drawRoundRect(38, 93, Canvas.width() - 77, 35, DEFAULT_ROUND_RECT, PRIMARY_COLOR);

    // Name
    Canvas.setTextSize(TEXT_BIG);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.setCursor(getCenterOffset(options[selectedIndex]), 110);
    Canvas.printf(options[selectedIndex].c_str());

    // Arrows for navigation
    Canvas.setTextColor(RECT_COLOR_DARK);
    Canvas.setCursor(17, 50);
    Canvas.printf("<");
    Canvas.setCursor(Canvas.width() - 30, 50);
    Canvas.printf(">");

    // Reset text color to default
    Canvas.setTextColor(PRIMARY_COLOR);
    Canvas.setTextSize(TEXT_MEDIUM);
    pushCanvas();
}

void CardputerView::horizontalSelectionWithoutIcons(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    const std::string& description1,
    const std::string& description2) {

    // Clear
    clearMainView(5);

    // Box frame
    Canvas.drawRoundRect(10, 35, Canvas.width() - 20, 90, DEFAULT_ROUND_RECT, PRIMARY_COLOR);

    // Infos
    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(PRIMARY_COLOR);
    Canvas.setCursor(getCenterOffset(description1), 48);
    Canvas.printf(description1.c_str());
    Canvas.setCursor(getCenterOffset(description2), 113);
    Canvas.printf(description2.c_str());

    // Name box
    Canvas.fillRoundRect(40, 63, Canvas.width() - 80, 35, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
    Canvas.drawRoundRect(40, 63, Canvas.width() - 80, 35, DEFAULT_ROUND_RECT, RECT_COLOR_LIGHT);

    // Name
    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.setCursor(getCenterOffset(options[selectedIndex]), 80);
    Canvas.printf(options[selectedIndex].c_str());

    // Arrows for navigation
    Canvas.setCursor(20, 78);
    Canvas.printf("<");
    Canvas.setCursor(Canvas.width() - 27, 78);
    Canvas.printf(">");

    // Reset text color to default
    Canvas.setTextColor(PRIMARY_COLOR);
    Canvas.setTextSize(TEXT_MEDIUM);
    pushCanvas();
}

void CardputerView::verticalSelection(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    size_t visibleRows,
    const std::vector<std::string>& optionLabels,
    const std::vector<std::string>& shortcuts,
    bool visibleMention) {

    IME& ime = IME::getInstance();

    if (options.empty()) {
        clearMainView();
        Canvas.setTextSize(TEXT_BIG);
        Canvas.fillRoundRect(48, 59, 142, 36, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
        Canvas.drawRoundRect(48, 59, 142, 36, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
        Canvas.drawCenterString(I18n::tr("No results").c_str(), 120, 70);
        
        if (!(ime.active() && ime.composing())) {
            pushCanvas();
            return;
        }
    } else {
        if (!optionLabels.empty()) {
            verticalSelectionWithLabelsAndShortcuts(options, selectedIndex, visibleRows, optionLabels, shortcuts, visibleMention);
        } else {
            verticalSelectionSimple(options, selectedIndex, visibleRows);
        }
    }

    if (ime.active() && ime.composing()) {
        // Clear bottom client area from Y=92
        Canvas.fillRect(0, 92, Canvas.width(), Canvas.height() - 92, BACKGROUND_COLOR);

        auto oldDatum = Canvas.getTextDatum();
        Canvas.setTextDatum(top_left);

        // Draw composition (e.g., > nihao) at Y = 93
        Canvas.setTextSize(TEXT_SMALL);
        Canvas.setTextColor(PRIMARY_COLOR);
        Canvas.drawString(("> " + std::string(ime.composition().c_str())).c_str(), 12, 93);

        // Draw candidates at Y = 112
        auto &cands = ime.candidates();
        int startX = 12;
        for (size_t i = 0; i < cands.size(); i++) {
            // Draw digit (Gray)
            Canvas.setTextColor(0x7BEF);
            Canvas.drawString(std::to_string(i + 1).c_str(), startX, 112);
            
            // Draw candidate character (White)
            Canvas.setTextColor(TEXT_COLOR);
            Canvas.drawString(cands[i].c_str(), startX + 6, 112);
            
            startX += 22; // 22px step
        }
        Canvas.setTextDatum(oldDatum);
        pushCanvas(); // redraw layout with overlay
    }
}

void CardputerView::verticalSelectionSimple(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    size_t visibleRows) {

    size_t totalOptions = options.size();
    size_t currentStartRow = selectedIndex / visibleRows * visibleRows;

    clearMainView();

    for (size_t i = 0; i < visibleRows; ++i) {
        size_t index = currentStartRow + i;
        if (index >= totalOptions) break;

        bool isSelected = (index == selectedIndex);
        int x = DEFAULT_MARGIN;
        int y = TOP_BAR_HEIGHT + (i * 26);

        drawRect(isSelected, DEFAULT_MARGIN, y, Canvas.width() - 13, 22, 0);

        Canvas.setCursor(x + 10, y + 12);
        Canvas.setTextSize(TEXT_LARGE);
        Canvas.setTextColor(TEXT_COLOR);

        int maxWidth = Canvas.width() - 30; // some padding for the scrollbar
        if (isSelected) {
            int scrollOffset = millis() / 250;
            std::string scrolled = scrollStringToWidth(options[index], maxWidth, scrollOffset);
            Canvas.printf(scrolled.c_str());
        } else {
            std::string truncated = truncateStringToWidth(options[index], maxWidth);
            Canvas.printf(truncated.c_str());
        }
    }

    // Scrollbar rendering
    if (totalOptions > visibleRows) {
        int trackX = Canvas.width() - 6;
        int trackY = TOP_BAR_HEIGHT + 2;
        int trackH = visibleRows * 26 - 4;
        Canvas.fillRect(trackX, trackY, 4, trackH, RECT_COLOR_DARK);
        
        int thumbH = max(6, (int)(trackH * visibleRows / totalOptions));
        int thumbY = trackY + (trackH - thumbH) * selectedIndex / (totalOptions - 1);
        Canvas.fillRect(trackX, thumbY, 4, thumbH, PRIMARY_COLOR);
    }
    pushCanvas();
}

void CardputerView::verticalSelectionWithLabelsAndShortcuts(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    size_t visibleRows,
    const std::vector<std::string>& optionLabels,
    const std::vector<std::string>& shortcuts,
    bool visibleMention
    ) {

    size_t totalOptions = options.size();
    size_t currentStartRow = selectedIndex / visibleRows * visibleRows;

    clearMainView();

    for (size_t i = 0; i < visibleRows; ++i) {
        size_t index = currentStartRow + i;
        if (index >= totalOptions) break;

        bool isSelected = (index == selectedIndex);
        int x = DEFAULT_MARGIN;
        int y = TOP_BAR_HEIGHT + (i * 26);

        drawRect(isSelected, DEFAULT_MARGIN, y, Canvas.width() - 13, 22, 0);

        // Label
        Canvas.setTextSize(TEXT_SMALL);
        auto labelWidth = Canvas.textWidth(optionLabels[index].c_str());
        Canvas.fillRoundRect(x, y, labelWidth+15, 22, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
        Canvas.drawRoundRect(x, y, labelWidth+16, 22, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
        Canvas.setCursor(x + 8, y + 12);
        Canvas.setTextColor(PRIMARY_COLOR);
        Canvas.printf(optionLabels[index].c_str());

        // Option principale
        auto truncatedOption = truncateString(options[index], 16);
        truncatedOption = (optionLabels[index] == "Pass" || optionLabels[index] == "Password" || optionLabels[index] == I18n::tr("Pass") || optionLabels[index] == I18n::tr("Password")) ? std::string(truncatedOption.size(), '*') : truncatedOption;
        
        if (isSelected && shortcuts.empty()) {
            Canvas.setCursor(labelWidth + 24, y + 12);
            Canvas.setTextSize(TEXT_WIDE);
            Canvas.setTextColor(TEXT_COLOR);
            Canvas.printf("< %s >", truncatedOption.c_str());
        } else {
            Canvas.setCursor(labelWidth + 28, y + 12);
            Canvas.setTextSize(TEXT_WIDE);
            Canvas.setTextColor(TEXT_COLOR);
            Canvas.printf(truncatedOption.c_str());
        }

        // Raccourci
        if (!shortcuts.empty()) {
            Canvas.fillRoundRect(Canvas.width() - 44, y - 1, 39, 22, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
            Canvas.drawRoundRect(Canvas.width() - 45, y, 40, 22, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
            Canvas.setTextColor(TEXT_COLOR);
            Canvas.setTextSize(TEXT_WIDE);
            Canvas.setCursor(Canvas.width() - 28, y+12);
            Canvas.printf(shortcuts[index].c_str());
        }

    }

    // Scrollbar rendering
    if (totalOptions > visibleRows) {
        int trackX = Canvas.width() - 6;
        int trackY = TOP_BAR_HEIGHT + 2;
        int trackH = visibleRows * 26 - 4;
        Canvas.fillRect(trackX, trackY, 4, trackH, RECT_COLOR_DARK);
        
        int thumbH = max(6, (int)(trackH * visibleRows / totalOptions));
        int thumbY = trackY + (trackH - thumbH) * selectedIndex / (totalOptions - 1);
        Canvas.fillRect(trackX, thumbY, 4, thumbH, PRIMARY_COLOR);
    }
    
    // Keyboard mention
    if (visibleMention) {
        Canvas.setTextSize(TEXT_WIDE);
        Canvas.setTextColor(PRIMARY_COLOR);
        std::string mention = I18n::tr("Plug in USB as keyboard");
        Canvas.setCursor(getCenterOffset(mention), 122);
        Canvas.printf(mention.c_str());
    }
    pushCanvas();
}

void CardputerView::subMessage(std::string message, int delayMs) {
    // Clear
    clearMainView(5);

    // Box frame
    Canvas.drawRoundRect(10, 35, Canvas.width() - 20, 90, DEFAULT_ROUND_RECT, PRIMARY_COLOR);

    // Description
    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.setCursor(getCenterOffset(message), 80);
    Canvas.printf(message.c_str());
    Canvas.setTextSize(TEXT_MEDIUM);

    pushCanvas();

    if (delayMs) {
        delay(delayMs);
    }
}

void CardputerView::stringPrompt(std::string label, std::string value, bool backButton, size_t minLength) {
    // Clear
    clearMainView(5);

    // Box frame
    Canvas.drawRoundRect(10, 35, Canvas.width() - 20, 90, DEFAULT_ROUND_RECT, PRIMARY_COLOR);

    // Description
    Canvas.setTextSize(TEXT_MEDIUM);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.setCursor(getCenterOffset(label), 48);
    Canvas.printf(label.c_str());

    // Draw Chinese IME status indicator ([拼] / [EN]) at X = 208, Y = 68 (right side of input box)
    IME& ime = IME::getInstance();
    Canvas.setTextSize(TEXT_MEDIUM);
    if (ime.active()) {
        Canvas.setTextColor(PRIMARY_COLOR);
        const char* indicator = (ime.scheme() == IME::WUBI) ? "[五]" : 
                               (ime.scheme() == IME::PINYIN) ? "[拼]" : "[双]";
        Canvas.drawString(indicator, 208, 68);
    } else {
        Canvas.setTextColor(0x7BEF); // Gray color for disabled status
        Canvas.drawString("[EN]", 208, 68);
    }

    // Safe UTF-8 truncation to prevent cutting middle bytes of Chinese chars
    std::string truncatedInput;
    if (value.length() > 20) {
        size_t start = value.length() - 20;
        while (start < value.length() && ((value[start] & 0xC0) == 0x80)) {
            start++;
        }
        truncatedInput = value.substr(start);
    } else {
        truncatedInput = value;
    }

    // Input box
    Canvas.setTextSize(TEXT_MEDIUM_LARGE);
    Canvas.fillRoundRect(42, 62, 146, 25, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.setCursor(51, 68); // Adjusted Y from 73 to 68 for perfect baseline centering
    Canvas.printf(truncatedInput.c_str());

    // Candidate bar or OK/Back buttons
    if (ime.active() && ime.composing()) {
        // Clear buttons area
        Canvas.fillRect(12, 92, Canvas.width() - 24, 30, BACKGROUND_COLOR);

        // Draw typing composition (e.g., > nihao)
        Canvas.setTextSize(TEXT_SMALL);
        Canvas.setTextColor(PRIMARY_COLOR);
        
        auto oldDatum = Canvas.getTextDatum();
        Canvas.setTextDatum(top_left);
        
        Canvas.drawString(("> " + std::string(ime.composition().c_str())).c_str(), 15, 93);

        // Draw candidates (compact inline, dual-color, precise gap)
        auto &cands = ime.candidates();
        int startX = 42;
        for (size_t i = 0; i < cands.size(); i++) {
            // Draw digit (Gray)
            Canvas.setTextColor(0x7BEF);
            Canvas.drawString(std::to_string(i + 1).c_str(), startX, 107);
            
            // Draw candidate character (White)
            Canvas.setTextColor(TEXT_COLOR);
            Canvas.drawString(cands[i].c_str(), startX + 6, 107);
            
            startX += 21; // 21px step
        }
        Canvas.setTextDatum(oldDatum);
    } else {
        size_t xPos = 110; 
        if (backButton) {
            // < button
            Canvas.fillRoundRect(53, 95, 40, 20, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
            Canvas.drawRoundRect(53, 95, 40, 20, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
            Canvas.setTextColor(TEXT_COLOR);
            Canvas.setTextSize(TEXT_MEDIUM);
            Canvas.setCursor(70, 100); // Centered text, adjusted Y from 105 to 100
            Canvas.printf("<");
            xPos = 135;
        }

        // Button ok
        if (value.length() < minLength) {
            Canvas.fillRoundRect(xPos-30, 95, 80, 20, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
            Canvas.drawRoundRect(xPos-30, 95, 80, 20, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
        } else {
            Canvas.fillRoundRect(xPos-30, 95, 80, 20, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
        }

        Canvas.setTextColor(TEXT_COLOR);
        Canvas.setTextSize(TEXT_MEDIUM);
        Canvas.setCursor(xPos+5, 104); // Centered text, adjusted Y from 106 to 100
        Canvas.printf("OK");
    }

    pushCanvas();
}

void CardputerView::confirmationPrompt(std::string label) {
    // Clear
    clearMainView(5);

    // Box frame
    Canvas.drawRoundRect(8, 35, Canvas.width() - 20, 90, DEFAULT_ROUND_RECT, PRIMARY_COLOR);

    // Description
    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(TEXT_COLOR);
    auto truncatedLabel= truncateString(label, 24);
    Canvas.setCursor(getCenterOffset(truncatedLabel), 62);
    Canvas.printf(truncatedLabel.c_str());
    Canvas.setTextSize(TEXT_MEDIUM);

    // < button
    Canvas.fillRoundRect(65, 85, 40, 20, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
    Canvas.drawRoundRect(65, 85, 40, 20, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
    Canvas.setCursor(81, 96);
    Canvas.printf("<");

    // ok button
    Canvas.fillRoundRect(128, 85, 40, 20, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
    Canvas.setCursor(142, 96);
    Canvas.printf("OK");
    pushCanvas();
}

void CardputerView::value(std::string label, std::string value) {
    clearMainView(5);

    // Initial text size
    float textSize = TEXT_BIG;

    // Adjust text size to fit the screen width
    adjustTextSizeToFit(value, Canvas.width() - 40, textSize);

    // Determine position
    auto x = getCenterOffset(value);
    auto y = 40;
    auto biggerThanScreen = Canvas.textWidth(value.c_str()) > Canvas.width();

    // Draw background if the text fits on the screen
    if (!biggerThanScreen) {
        y = 60;
        Canvas.fillRoundRect(x - 9, y - 15, Canvas.textWidth(value.c_str()) + 18, 32, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
        Canvas.drawRoundRect(x - 9, y - 15, Canvas.textWidth(value.c_str()) + 18, 32, DEFAULT_ROUND_RECT, RECT_COLOR_LIGHT);
    }

    Canvas.setCursor(x, y);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.printf(value.c_str());

    // Display "M" button
    Canvas.setTextSize(TEXT_MEDIUM);
    Canvas.fillRoundRect(15, 105, 18, 16, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.setCursor(20, 114);
    Canvas.printf("m");

    Canvas.setCursor(38, 114);
    Canvas.setTextColor(PRIMARY_COLOR);
    Canvas.printf(I18n::tr("modify").c_str());

    // Display "OK" button
    Canvas.fillRoundRect(125, 105, 26, 16, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
    Canvas.setTextColor(TEXT_COLOR);
    Canvas.setCursor(130, 114);
    Canvas.printf("ok");

    Canvas.setCursor(156, 114);
    Canvas.setTextColor(PRIMARY_COLOR);
    Canvas.printf(I18n::tr("type").c_str());

    Canvas.setTextColor(TEXT_COLOR);
    pushCanvas();
}

void CardputerView::drawRect(bool selected, uint8_t margin, uint16_t startY, uint16_t sizeX, uint16_t sizeY, uint16_t stepY) {
        // Draw rect
        if (selected) {
            Canvas.fillRoundRect(margin, startY + stepY, sizeX, sizeY, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
            Canvas.setTextColor(TEXT_COLOR);
        } else {
            Canvas.fillRoundRect(margin, startY + stepY , sizeX, sizeY, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
            Canvas.drawRoundRect(margin, startY + stepY, sizeX, sizeY, DEFAULT_ROUND_RECT, PRIMARY_COLOR);
            Canvas.setTextColor(TEXT_COLOR);
        }
}

void CardputerView::drawSubMenuReturn(uint8_t x, uint8_t y) {
    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(PRIMARY_COLOR);
    Canvas.setCursor(x, y);
    Canvas.printf("<");
}

void CardputerView::drawSearchIcon(int x, int y, int size, uint16_t color) {
    int radius = size / 2;
    int handleLength = size / 2;

    // Dessiner cercle
    Canvas.drawCircle(x, y, radius, color);
    // Dessiner poignée
    Canvas.drawLine(x + radius, y + radius, x + radius + handleLength, y + radius + handleLength, color);
}

void CardputerView::clearMainView(uint8_t offsetY) {
    Canvas.fillRect(0, TOP_BAR_HEIGHT-offsetY, Canvas.width(), Canvas.height(), BACKGROUND_COLOR);
}

void CardputerView::clearTopBar() {
    Canvas.fillRect(0, 0, Canvas.width(), TOP_BAR_HEIGHT, BACKGROUND_COLOR);
}

void CardputerView::debug(const std::string& message) {
    Canvas.setTextSize(TEXT_MEDIUM);
    Canvas.fillScreen(TFT_BLACK);
    Canvas.setCursor(100, 10);
    Canvas.printf("DEBUG");
    Canvas.setCursor(10, 50);
    Canvas.printf(message.c_str());
    delay(3000);
}

void CardputerView::setBrightness(uint16_t brightness) {
    Display->setBrightness(brightness);
}

uint8_t CardputerView::getBrightness() {
    return Display->getBrightness();
}

int CardputerView::getCenterOffset(const std::string& text, int screenWidth) {
    // Measure the width of the text in pixels using the current font and size
    int textWidth = Canvas.textWidth(text.c_str());

    // Calculate the centered X position
    return (screenWidth - textWidth) / 2;
}

void CardputerView::drawVaultIcon(int x, int y, uint16_t color, size_t w, size_t h) {
    // Taille ajustée de l'icône
    int width = w;  // Largeur du coffre
    int height = h; // Hauteur de la base
    int lidHeight = 20; // Hauteur du couvercle

    // Fond de l'icône
    Canvas.fillRect(x - 5, y - 5, width + 10, height + lidHeight + 10, BACKGROUND_COLOR);

    // Dessin du coffre
    // Base rectangulaire du coffre
    Canvas.fillRect(x, y + lidHeight, width, height, PRIMARY_COLOR);

    // Dessin du couvercle
    Canvas.fillRect(x, y, width, lidHeight, PRIMARY_COLOR);

    // Dessin de la séparation entre le couvercle et la base
    Canvas.drawLine(x, y + lidHeight, x + width, y + lidHeight, RECT_COLOR_DARK);

    // Ajout d'une poignée rectangulaire sur le couvercle
    int handleWidth = 30;
    int handleHeight = 5;
    Canvas.fillRect(x + (width / 2) - (handleWidth / 2), y + 5, handleWidth, handleHeight, RECT_COLOR_DARK);

    // Serrure centrale
    int lockWidth = 12;
    int lockHeight = 18;
    int lockX = x + (width / 2) - (lockWidth / 2);
    int lockY = y + lidHeight + (height / 2) - (lockHeight / 2);
    Canvas.fillRect(lockX, lockY, lockWidth, lockHeight, RECT_COLOR_DARK);

    // Dessin de l'intérieur de la serrure (cylindre)
    int lockInnerWidth = 4;
    int lockInnerHeight = 6;
    int lockInnerX = lockX + (lockWidth / 2) - (lockInnerWidth / 2);
    int lockInnerY = lockY + 6;
    Canvas.fillRect(lockInnerX, lockInnerY, lockInnerWidth, lockInnerHeight, PRIMARY_COLOR);

    // Renforcement visuel avec des contours
    Canvas.drawRect(x, y, width, lidHeight, RECT_COLOR_DARK); // Contour du couvercle
    Canvas.drawRect(x, y + lidHeight, width, height, RECT_COLOR_DARK); // Contour de la base

    // Ajout de renforts sur le coffre
    int strapWidth = 4;
    Canvas.fillRect(x + 10, y + lidHeight, strapWidth, height, RECT_COLOR_DARK); // Renfort gauche
    Canvas.fillRect(x + width - 10 - strapWidth, y + lidHeight, strapWidth, height, RECT_COLOR_DARK); // Renfort droit
}

void CardputerView::drawSettingsIcon(int x, int y) {
  Canvas.fillRect(x,y,80,80,BACKGROUND_COLOR);
  int i=0;
  for(i=0;i<6;i++) {
    Canvas.fillArc(40 + x, 40 + y, 30, 20, 15 + 60 * i, 45 + 60 * i, PRIMARY_COLOR);
  }
  Canvas.fillArc(40 + x, 40 + y, 22, 8, 0, 360, PRIMARY_COLOR);
}

void CardputerView::drawFileIcon(int x, int y) {
    Canvas.fillRect(x-10, y, 90, 80, BACKGROUND_COLOR);

    int iconW = 58;  // Largeur de l'icône
    int iconH = 72;  // Hauteur de l'icône
    int foldSize = iconH / 4;  // Taille du pli en haut à droite

    // Dessin du fichier
    Canvas.fillRect(x, y, iconW, iconH, RECT_COLOR_DARK);
    Canvas.drawRect(x, y, iconW, iconH, PRIMARY_COLOR);

    // Effacer les coins pour le pli
    Canvas.fillRect(x + iconW - foldSize, y - 1, foldSize, 2, BACKGROUND_COLOR);
    Canvas.fillRect(x + iconW - 1, y, 2, foldSize, BACKGROUND_COLOR);
    Canvas.fillTriangle(x + iconW, y, x + iconW - foldSize, y, x + iconW, y + foldSize, BACKGROUND_COLOR);

    // Dessin du pli
    Canvas.drawTriangle(
        x + iconW - foldSize, y,
        x + iconW - foldSize, y + foldSize - 1,
        x + iconW - 1, y + foldSize - 1,
        PRIMARY_COLOR
    );

    // Dessin du petit coffre au centre
    int chestWidth = iconW / 2;  // Largeur du coffre
    int chestHeight = iconH / 4;  // Hauteur du coffre
    int chestX = x + (iconW / 2) - (chestWidth / 2);  // Centrage horizontal
    int chestY = y + (iconH / 2) - (chestHeight / 2);  // Centrage vertical
    int lidHeight = chestHeight / 3;  // Hauteur du couvercle

    // Base du coffre
    Canvas.fillRect(chestX, chestY + lidHeight, chestWidth, chestHeight - lidHeight, PRIMARY_COLOR);
    Canvas.drawRect(chestX, chestY + lidHeight, chestWidth, chestHeight - lidHeight, RECT_COLOR_DARK);

    // Couvercle du coffre
    Canvas.fillRect(chestX, chestY, chestWidth, lidHeight, PRIMARY_COLOR);
    Canvas.drawRect(chestX, chestY, chestWidth, lidHeight, RECT_COLOR_DARK);

    // Serrure du coffre
    int lockWidth = chestWidth / 6;
    int lockHeight = chestHeight / 6;
    int lockX = chestX + (chestWidth / 2) - (lockWidth / 2);
    int lockY = chestY + lidHeight + (chestHeight / 2) - (lockHeight / 2);
    Canvas.fillRect(lockX, lockY-4, lockWidth, lockHeight, RECT_COLOR_DARK);
}

void CardputerView::drawSdCardIcon(int x, int y) {
    Canvas.fillRect(x-10, y, 90, 80, BACKGROUND_COLOR);

    // Taille de l'icône
    int cardWidth = 60;  // Largeur de la carte SD
    int cardHeight = 70; // Hauteur de la carte SD
    int notchWidth = 12; // Largeur de l'encoche
    int notchHeight = 15; // Hauteur de l'encoche

    // Dessiner le corps principal de la carte SD
    Canvas.drawRoundRect(x, y, cardWidth, cardHeight, DEFAULT_ROUND_RECT, PRIMARY_COLOR);

    // Dessiner les contacts métalliques
    int contactWidth = 6; // Largeur de chaque contact
    int contactSpacing = 4; // Espacement entre les contacts
    int numContacts = 5; // Nombre de contacts
    int contactStartX = x + 7;
    int contactStartY = y + cardHeight - 10 + 2;

    // Ajouter des détails au centre de la carte SD
    int innerRectX = x + 8;
    int innerRectY = y + 8;
    int innerRectWidth = cardWidth - 16;
    int innerRectHeight = cardHeight - 20;
    Canvas.fillRoundRect(innerRectX, innerRectY, innerRectWidth, innerRectHeight, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);
    Canvas.drawRoundRect(innerRectX, innerRectY, innerRectWidth, innerRectHeight, DEFAULT_ROUND_RECT, PRIMARY_COLOR);

    // // Dessiner "SD" au milieu du carré central
    int textX = innerRectX + innerRectWidth / 2;
    int textY = innerRectY + 10 + innerRectHeight / 2;

    Canvas.setTextSize(2); // Taille du texte
    Canvas.setTextColor(PRIMARY_COLOR);
    Canvas.setCursor(textX - (Canvas.textWidth("SD") / 2), textY - (Canvas.fontHeight() / 2));
    Canvas.print("SD");


    for (int i = 0; i < numContacts; i++) {
        Canvas.fillRect(contactStartX + i * (contactWidth + contactSpacing), contactStartY, contactWidth, 6, PRIMARY_COLOR);
    }
}

void CardputerView::drawLockIcon(int x, int y, uint16_t color, size_t w, size_t h) {
    Canvas.fillRect(x-10, y, 90, 80, BACKGROUND_COLOR);
    int lockWidth = w;     // Largeur du corps du cadenas
    int lockHeight = h;    // Hauteur du corps du cadenas
    int shackleWidth = 40;  // Largeur de l'anse
    int shackleHeight = 20; // Hauteur de l'anse
    int shackleOffset = 10; // Décalage vertical de l'anse par rapport au corps

    // Fond de l'icône
    Canvas.fillRect(x - lockWidth / 2 - 2, y - shackleHeight - lockHeight - 4, 
                      lockWidth + 4, lockHeight + shackleHeight + 6, BACKGROUND_COLOR);

    // Dessiner l'anse
    int shackleStartX = x - shackleWidth / 2;
    int shackleStartY = y - lockHeight - shackleOffset;
    Canvas.fillArc(shackleStartX + shackleWidth / 2, shackleStartY + shackleHeight / 2,
                     shackleWidth / 2, shackleWidth / 2 - 4, 180, 360, color);

    // Dessiner le corps du cadenas
    int lockX = x - lockWidth / 2;
    int lockY = y - lockHeight;
    Canvas.fillRect(lockX, lockY, lockWidth, lockHeight, color);

    // Dessiner l'intérieur du cadenas
    int innerLockWidth = lockWidth - 4;
    int innerLockHeight = lockHeight - 4;
    Canvas.fillRect(lockX + 2, lockY + 2, innerLockWidth, innerLockHeight, RECT_COLOR_DARK);

    // Ajouter un cercle pour représenter la serrure
    int lockCenterX = lockX + lockWidth / 2;
    int lockCenterY = lockY + lockHeight / 2;
    int lockHoleRadius = 5;

    Canvas.drawCircle(lockCenterX, lockCenterY, lockHoleRadius, RECT_COLOR_DARK);
    Canvas.fillCircle(lockCenterX, lockCenterY, lockHoleRadius - 2, color);
}

void CardputerView::drawPlusIcon(int x, int y, uint16_t color) {
    Canvas.fillRect(x-30, y-90, 120, 90, BACKGROUND_COLOR);
    int size = 50;
    int thickness = size / 5; // Épaisseur des lignes
    int halfSize = size / 2;

    // Fond de l'icône
    Canvas.fillRect(x - size / 2 - 2, y - size / 2 - 2, size + 4, size + 4, BACKGROUND_COLOR);

    // Ligne horizontale
    Canvas.fillRect(x - halfSize, y - thickness / 2, size, thickness, RECT_COLOR_DARK);
    Canvas.drawRect(x - halfSize, y - thickness / 2, size, thickness, color);

    // Ligne verticale
    Canvas.fillRect(x - thickness / 2, y - halfSize, thickness, size, RECT_COLOR_DARK);
    Canvas.drawRect(x - thickness / 2, y - halfSize, thickness, size, color);
}

void CardputerView::drawMinusIcon(int x, int y, uint16_t color) {
    Canvas.fillRect(x-30, y-90, 120, 90, BACKGROUND_COLOR);
    int size = 50;
    int thickness = size / 5;
    int halfSize = size / 2;

    // Fond de l'icône
    Canvas.fillRect(x - size / 2 - 2, y - size / 2 - 2, size + 4, size + 4, BACKGROUND_COLOR);

    // Ligne horizontale
    Canvas.fillRect(x - halfSize, y - thickness / 2, size, thickness, RECT_COLOR_DARK);
    Canvas.drawRect(x - halfSize, y - thickness / 2, size, thickness, color);
}


std::string CardputerView::truncateString(const std::string& input, size_t maxLength) {
    // UTF-8 character length counting & truncating safe logic
    size_t charCount = 0;
    size_t byteIdx = 0;
    while (byteIdx < input.size()) {
        unsigned char c = (unsigned char)input[byteIdx];
        if (c < 0x80) byteIdx += 1;
        else if ((c & 0xE0) == 0xC0) byteIdx += 2;
        else if ((c & 0xF0) == 0xE0) byteIdx += 3;
        else if ((c & 0xF8) == 0xF0) byteIdx += 4;
        else byteIdx += 1;
        
        charCount++;
        if (charCount >= maxLength && byteIdx < input.size()) {
            return input.substr(0, byteIdx) + "..";
        }
    }
    return input;
}

std::vector<std::string> CardputerView::splitUtf8(const std::string& input) {
    std::vector<std::string> chars;
    size_t byteIdx = 0;
    while (byteIdx < input.size()) {
        unsigned char c = (unsigned char)input[byteIdx];
        size_t len = 1;
        if (c < 0x80) len = 1;
        else if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        else len = 1;
        
        if (byteIdx + len <= input.size()) {
            chars.push_back(input.substr(byteIdx, len));
        } else {
            chars.push_back(input.substr(byteIdx));
        }
        byteIdx += len;
    }
    return chars;
}

std::string CardputerView::truncateStringToWidth(const std::string& input, int maxWidth) {
    std::vector<std::string> chars = splitUtf8(input);
    std::string current = "";
    for (const auto& ch : chars) {
        if (Canvas.textWidth((current + ch + "..").c_str()) > maxWidth) {
            return current + "..";
        }
        current += ch;
    }
    return input;
}

std::string CardputerView::scrollStringToWidth(const std::string& input, int maxWidth, int scrollOffset) {
    std::vector<std::string> chars = splitUtf8(input);
    if (Canvas.textWidth(input.c_str()) <= maxWidth) {
        return input;
    }
    
    int numChars = chars.size();
    int totalTicks = numChars + 8;
    int tick = scrollOffset % totalTicks;
    int shift = 0;
    if (tick > 4) {
        shift = tick - 4;
        if (shift > numChars - 4) {
            shift = numChars - 4;
        }
    }
    
    std::string result = "";
    for (int i = shift; i < numChars; ++i) {
        if (Canvas.textWidth((result + chars[i]).c_str()) > maxWidth) {
            break;
        }
        result += chars[i];
    }
    return result;
}

void CardputerView::adjustTextSizeToFit(const std::string& text, uint16_t maxWidth, float textSize) {
    Canvas.setTextSize(textSize);
    
    while (Canvas.textWidth(text.c_str()) > maxWidth && textSize > TEXT_WIDE) {
        textSize-= 0.01; // Réduit progressivement la taille du texte
        Canvas.setTextSize(textSize);
    }
}

void CardputerView::drawCsvImportIcon(int x, int y) {
    Canvas.fillRect(x - 10, y, 90, 80, BACKGROUND_COLOR);

    int cardWidth = 60;
    int cardHeight = 70;

    // 绘制框体
    Canvas.drawRoundRect(x, y, cardWidth, cardHeight, DEFAULT_ROUND_RECT, PRIMARY_COLOR);

    // 内部背景
    int innerX = x + 6;
    int innerY = y + 6;
    int innerW = cardWidth - 12;
    int innerH = cardHeight - 12;
    Canvas.fillRoundRect(innerX, innerY, innerW, innerH, DEFAULT_ROUND_RECT, RECT_COLOR_DARK);

    // "CSV" 文字
    Canvas.setTextSize(2);
    Canvas.setTextColor(PRIMARY_COLOR);
    Canvas.setCursor(x + 13, y + 16);
    Canvas.print("CSV");

    // 向下导入箭头
    int arrowX = x + 30;
    int arrowY = y + 44;
    Canvas.fillRect(arrowX - 3, arrowY - 8, 6, 12, PRIMARY_COLOR);
    Canvas.fillTriangle(arrowX - 8, arrowY + 4, arrowX + 8, arrowY + 4, arrowX, arrowY + 12, PRIMARY_COLOR);
}

int CardputerView::getFilteredBatteryLevel() {
    static float filteredLevel = -1.0f;
    static uint32_t lastReadMs = 0;
    
    int raw = M5.Power.getBatteryLevel();
    if (raw < 0) raw = 0;
    if (raw > 100) raw = 100;
    
    uint32_t now = millis();
    if (filteredLevel < 0) {
        filteredLevel = raw;
        lastReadMs = now;
    } else if (now - lastReadMs > 2000) {
        if (abs(raw - (int)filteredLevel) > 15) {
            filteredLevel = raw;
        } else {
            filteredLevel = 0.1f * raw + 0.9f * filteredLevel;
        }
        lastReadMs = now;
    }
    
    return (int)(filteredLevel + 0.5f);
}

void CardputerView::drawKeyboardIcon(int x, int y) {
    // Clear area
    Canvas.fillRect(x - 10, y, 90, 80, BACKGROUND_COLOR);

    // Keyboard case (X size = 70, Y size = 45)
    int kbX = x - 5;
    int kbY = y + 15;
    int kbW = 70;
    int kbH = 45;
    Canvas.fillRoundRect(kbX, kbY, kbW, kbH, 6, RECT_COLOR_DARK);
    Canvas.drawRoundRect(kbX, kbY, kbW, kbH, 6, PRIMARY_COLOR);

    // Draw little key grids
    // Row 1 keys
    for (int i = 0; i < 6; i++) {
        Canvas.fillRoundRect(kbX + 6 + i * 10, kbY + 6, 7, 6, 1, PRIMARY_COLOR);
    }
    // Row 2 keys
    for (int i = 0; i < 6; i++) {
        Canvas.fillRoundRect(kbX + 8 + i * 10, kbY + 16, 7, 6, 1, PRIMARY_COLOR);
    }
    // Row 3 keys
    for (int i = 0; i < 2; i++) {
        Canvas.fillRoundRect(kbX + 6 + i * 10, kbY + 26, 7, 6, 1, PRIMARY_COLOR);
    }
    // Spacebar
    Canvas.fillRoundRect(kbX + 27, kbY + 26, 22, 6, 1, PRIMARY_COLOR);
    // Right side key
    Canvas.fillRoundRect(kbX + 53, kbY + 26, 7, 6, 1, PRIMARY_COLOR);

    // Row 4 keys
    for (int i = 0; i < 4; i++) {
        int xOffset = (i < 2) ? (6 + i * 10) : (33 + (i - 2) * 10);
        Canvas.fillRoundRect(kbX + xOffset, kbY + 36, 7, 5, 1, PRIMARY_COLOR);
    }
}

void CardputerView::drawUsbKeyboardScreen(const std::string& typedText, char lastKey) {
    auto oldDatum = Canvas.getTextDatum();
    Canvas.setTextDatum(top_left);

    // 1. Redraw top bar
    topBar(I18n::tr("Keyboard"), true, false, true);

    // 2. Clear client area (from Y=30 to Y=135)
    Canvas.fillRect(0, 30, Canvas.width(), Canvas.height() - 30, BACKGROUND_COLOR);

    // 3. Typed text preview (Upper area, shifted to X=12, Y=42 and Y=55/70)
    Canvas.setTextSize(TEXT_SMALL);
    Canvas.setTextColor(0x7BEF); // Gray
    Canvas.drawString(I18n::tr("Typed & Sent:").c_str(), 12, 42);

    Canvas.setTextSize(TEXT_MEDIUM);
    Canvas.setTextColor(TEXT_COLOR); // White
    
    // Perform UTF-8 pixel-width aware text wrapping for up to 2 lines
    std::string line1 = "";
    std::string line2 = "";
    int curWidth = 0;
    size_t idx = 0;
    size_t len = typedText.length();
    int maxWidth = 216; // 240 - 12 (left) - 12 (right)

    // First line
    while (idx < len && curWidth < maxWidth) {
        unsigned char c = typedText[idx];
        int charLen = 1;
        int charWidth = 6;
        if ((c & 0x80) != 0) {
            if ((c & 0xE0) == 0xC0) charLen = 2;
            else if ((c & 0xF0) == 0xE0) { charLen = 3; charWidth = 12; }
            else if ((c & 0xF8) == 0xF0) charLen = 4;
        }
        if (idx + charLen > len) break;
        if (curWidth + charWidth > maxWidth) break;
        
        line1 += typedText.substr(idx, charLen);
        curWidth += charWidth;
        idx += charLen;
    }

    // Second line
    curWidth = 0;
    while (idx < len && curWidth < maxWidth) {
        unsigned char c = typedText[idx];
        int charLen = 1;
        int charWidth = 6;
        if ((c & 0x80) != 0) {
            if ((c & 0xE0) == 0xC0) charLen = 2;
            else if ((c & 0xF0) == 0xE0) { charLen = 3; charWidth = 12; }
            else if ((c & 0xF8) == 0xF0) charLen = 4;
        }
        if (idx + charLen > len) break;
        
        // If it exceeds line width and there are more characters, append ellipsis and stop
        if (curWidth + charWidth > (maxWidth - 12) && idx + charLen < len) {
            line2 += "...";
            break;
        }
        
        line2 += typedText.substr(idx, charLen);
        curWidth += charWidth;
        idx += charLen;
    }

    Canvas.drawString(line1.c_str(), 12, 55);
    if (!line2.empty()) {
        Canvas.drawString(line2.c_str(), 12, 70);
    }

    // 4. IME status & composition (Lower area, shifted to X=12, Y=92 and Y=112)
    IME& ime = IME::getInstance();
    int curY = 92;
    Canvas.setTextSize(TEXT_MEDIUM);
    if (ime.active()) {
        Canvas.setTextColor(PRIMARY_COLOR); 
        Canvas.drawString("[拼]", 12, curY);

        if (ime.composing()) {
            Canvas.setTextColor(PRIMARY_COLOR);
            Canvas.drawString(("> " + std::string(ime.composition().c_str())).c_str(), 42, curY);
            
            // Draw candidates list (compact inline, dual-color, precise gap) (Y = 112)
            Canvas.setTextSize(TEXT_SMALL);
            auto &cands = ime.candidates();
            int startX = 12;
            for (size_t i = 0; i < cands.size(); i++) {
                // Draw digit (Gray)
                Canvas.setTextColor(0x7BEF);
                Canvas.drawString(std::to_string(i + 1).c_str(), startX, curY + 20);
                
                // Draw candidate character (White)
                Canvas.setTextColor(TEXT_COLOR);
                Canvas.drawString(cands[i].c_str(), startX + 6, curY + 20);
                
                startX += 22; // 22px step for perfect horizontal layout at 12px left margin
            }
        }
    } else {
        Canvas.setTextColor(0x7BEF); 
        Canvas.drawString("[EN]", 12, curY);
    }

    Canvas.setTextDatum(oldDatum);
    pushCanvas();
}

}

