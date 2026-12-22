#include "CardputerView.h"
#include "Models/RecordingItem.h"
#include <Services/I18nService.h>
#include "Services/IME/IME.h"
#include <cmath>

namespace views {

M5GFX* CardputerView::Display = nullptr;
M5Canvas CardputerView::Canvas;

namespace {
inline int roundPx(float v) {
    return static_cast<int>(v >= 0.0f ? (v + 0.5f) : (v - 0.5f));
}

bool containsIgnoreCase(const std::string& haystack, const char* needle) {
    if (!needle || !*needle) return false;
    std::string h = haystack;
    std::string n = needle;
    for (auto& c : h) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (auto& c : n) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return h.find(n) != std::string::npos;
}

char lookupChineseInitial(uint32_t cp) {
    struct Entry { uint32_t cp; char init; };
    static const Entry kTable[] = {
        {0x4E00, 'Y'}, // 一
        {0x4E07, 'W'}, // 万
        {0x4E09, 'S'}, // 三
        {0x4E0A, 'S'}, // 上
        {0x4E0B, 'X'}, // 下
        {0x4E2D, 'Z'}, // 中
        {0x4E3B, 'Z'}, // 主
        {0x4E4B, 'Z'}, // 之
        {0x4E50, 'L'}, // 乐
        {0x4E66, 'S'}, // 书
        {0x4E91, 'Y'}, // 云
        {0x4EA4, 'J'}, // 交
        {0x4EAC, 'J'}, // 京
        {0x4EBA, 'R'}, // 人
        {0x4F01, 'Q'}, // 企
        {0x4F18, 'Y'}, // 优
        {0x4F1A, 'H'}, // 会
        {0x4F4F, 'Z'}, // 住
        {0x4F53, 'T'}, // 体
        {0x4FDD, 'B'}, // 保
        {0x4FE1, 'X'}, // 信
        {0x5065, 'J'}, // 健
        {0x5149, 'G'}, // 光
        {0x5168, 'Q'}, // 全
        {0x516C, 'G'}, // 公
        {0x5174, 'X'}, // 兴
        {0x519C, 'N'}, // 农
        {0x521B, 'C'}, // 创
        {0x534E, 'H'}, // 华
        {0x535A, 'B'}, // 博
        {0x5361, 'K'}, // 卡
        {0x5373, 'J'}, // 即
        {0x53D1, 'F'}, // 发
        {0x53F0, 'T'}, // 台
        {0x5408, 'H'}, // 合
        {0x54D4, 'B'}, // 哔
        {0x5546, 'S'}, // 商
        {0x5609, 'J'}, // 嘉
        {0x56FD, 'G'}, // 国
        {0x5728, 'Z'}, // 在
        {0x5730, 'D'}, // 地
        {0x5916, 'W'}, // 外
        {0x5927, 'D'}, // 大
        {0x5929, 'T'}, // 天
        {0x597D, 'H'}, // 好
        {0x5B66, 'X'}, // 学
        {0x5B89, 'A'}, // 安
        {0x5B9D, 'B'}, // 宝
        {0x5B9E, 'S'}, // 实
        {0x5BA2, 'K'}, // 客
        {0x5BB6, 'J'}, // 家
        {0x5BC6, 'M'}, // 密
        {0x5C0F, 'X'}, // 小
        {0x5DE5, 'G'}, // 工
        {0x5E02, 'S'}, // 市
        {0x5E10, 'Z'}, // 帐
        {0x5E73, 'P'}, // 平
        {0x5E7F, 'G'}, // 广
        {0x5E93, 'K'}, // 库
        {0x5E97, 'D'}, // 店
        {0x5EFA, 'J'}, // 建
        {0x5F00, 'K'}, // 开
        {0x5F71, 'Y'}, // 影
        {0x5FAE, 'W'}, // 微
        {0x5FEB, 'K'}, // 快
        {0x601D, 'S'}, // 思
        {0x6211, 'W'}, // 我
        {0x6237, 'H'}, // 户
        {0x624B, 'S'}, // 手
        {0x6280, 'J'}, // 技
        {0x6296, 'D'}, // 抖
        {0x62DB, 'Z'}, // 招
        {0x636E, 'J'}, // 据
        {0x641C, 'S'}, // 搜
        {0x652F, 'Z'}, // 支
        {0x653F, 'Z'}, // 政
        {0x6559, 'J'}, // 教
        {0x6570, 'S'}, // 数
        {0x65B0, 'X'}, // 新
        {0x6613, 'Y'}, // 易
        {0x667A, 'Z'}, // 智
        {0x670D, 'F'}, // 服
        {0x673A, 'J'}, // 机
        {0x6781, 'J'}, // 极
        {0x6821, 'X'}, // 校
        {0x6D4B, 'C'}, // 测
        {0x6D77, 'H'}, // 海
        {0x6DD8, 'T'}, // 淘
        {0x6EF4, 'D'}, // 滴
        {0x706B, 'H'}, // 火
        {0x7231, 'A'}, // 爱
        {0x73AF, 'H'}, // 环
        {0x7528, 'Y'}, // 用
        {0x7535, 'D'}, // 电
        {0x767E, 'B'}, // 百
        {0x76F4, 'Z'}, // 直
        {0x77E5, 'Z'}, // 知
        {0x793E, 'S'}, // 社
        {0x79D1, 'K'}, // 科
        {0x7A0B, 'C'}, // 程
        {0x7F51, 'W'}, // 网
        {0x7F8E, 'M'}, // 美
        {0x817E, 'T'}, // 腾
        {0x827A, 'Y'}, // 艺
        {0x8282, 'J'}, // 节
        {0x8292, 'M'}, // 芒
        {0x82F9, 'P'}, // 苹
        {0x83DC, 'C'}, // 菜
        {0x8682, 'M'}, // 蚂
        {0x884C, 'H'}, // 行
        {0x897F, 'X'}, // 西
        {0x8D22, 'C'}, // 财
        {0x8D26, 'Z'}, // 账
        {0x8D44, 'Z'}, // 资
        {0x8DEF, 'L'}, // 路
        {0x8F6F, 'R'}, // 软
        {0x90AE, 'Y'}, // 邮
        {0x91D1, 'J'}, // 金
        {0x94F6, 'Y'}, // 银
        {0x95F2, 'X'}, // 闲
        {0x963F, 'A'}, // 阿
        {0x96C5, 'Y'}, // 雅
        {0x97F3, 'Y'}, // 音
        {0x9879, 'X'}, // 项
        {0x98CE, 'F'}, // 风
        {0x9A6C, 'M'}, // 马
        {0x9AD8, 'G'}, // 高
        {0x9C7C, 'Y'}, // 鱼
    };
    size_t lo = 0, hi = sizeof(kTable) / sizeof(kTable[0]);
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (kTable[mid].cp == cp) return kTable[mid].init;
        if (kTable[mid].cp < cp) lo = mid + 1;
        else hi = mid;
    }
    return '#';
}

char getInitialLetter(const std::string& text) {
    size_t i = 0;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) ++i;
    if (i >= text.size()) return '#';

    unsigned char c = static_cast<unsigned char>(text[i]);
    if (c >= 'a' && c <= 'z') return static_cast<char>(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z') return static_cast<char>(c);

    // 3-byte UTF-8 Chinese character (U+0800 .. U+FFFF)
    if ((c & 0xF0) == 0xE0 && i + 2 < text.size()) {
        auto& ime = IME::getInstance();
        if (!ime.loaded()) {
            ime.begin();
        }
        char init = ime.getPinyinInitial(text.data() + i, 3);
        if (init >= 'a' && init <= 'z') {
            return static_cast<char>(init - 'a' + 'A');
        }
        uint32_t cp = ((static_cast<uint32_t>(c & 0x0F)) << 12) |
                      ((static_cast<uint32_t>(static_cast<unsigned char>(text[i + 1]) & 0x3F)) << 6) |
                      static_cast<uint32_t>(static_cast<unsigned char>(text[i + 2]) & 0x3F);
        return lookupChineseInitial(cp);
    }
    return '#';
}
} // namespace

CardputerView::CardputerView()
    : screenOffsetX_(0.0f, &lilt::Springs::Smooth),
      screenOffsetY_(0.0f, &lilt::Springs::Smooth),
      topBarTitleX_(0.0f, &lilt::Springs::Smooth),
      imeBadgePop_(0.0f, &lilt::Springs::ChipSpring),
      cardOffsetX_(0.0f, &lilt::Springs::Default),
      errorShakeX_(0.0f, &lilt::Springs::Bouncy),
      imeSheetY_(45.0f, &lilt::Springs::Smooth),
      scrollThumbY_(0.0f, &lilt::Springs::Snappy),
      scrollThumbH_(16.0f, &lilt::Springs::Snappy),
      chipIndicatorX_(0.0f, &lilt::Springs::ChipSpring),
      okFillProgress_(0.0f, &lilt::Springs::ChipSpring),
      subMsgResult_(0.0f, &lilt::Springs::Snappy) {
    imeBadgePop_.setPrecision(0.01f);
    okFillProgress_.setPrecision(0.01f);
    subMsgResult_.setPrecision(0.01f);
    for (size_t i = 0; i < MAX_WAVE_ROWS; ++i) {
        waveSprings_[i] = lilt::Springs::Default;
        rowOffsets_[i].setSpring(&waveSprings_[i]);
    }
}

void CardputerView::initialize() {
    Display = &M5Cardputer.Display;
    Display->setRotation(0);
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    Display->fillScreen(pal.bg);

    Canvas.createSprite(240, 135);
    Canvas.setTextColor(pal.textOnBg);
    Canvas.setTextDatum(middle_center);
    Canvas.setFont(&fonts::efontCN_14);
    lastFrameMs_ = millis();
}

void CardputerView::pushCanvas() {
    Canvas.pushSprite(Display, 0, 0);
}

bool CardputerView::isAnimating() const {
    if (lilt::Scheduler::busy()) return true;
    if (activeScreen_ == ActiveScreen::Welcome) return true;
    if (activeScreen_ == ActiveScreen::VerticalSimple || activeScreen_ == ActiveScreen::VerticalDetailed) {
        if (marquee_.animating()) return true;
    }
    if (activeScreen_ == ActiveScreen::SubMessage && subMsgCache_.kind == SubMsgKind::Loading) {
        return true;
    }
    if (activeScreen_ == ActiveScreen::StringPrompt) {
        return true; // Caret blink
    }
    return false;
}

void CardputerView::stepClockAndAnimations() {
    uint32_t now = millis();
    float dt = (lastFrameMs_ == 0) ? 0.016f : (static_cast<float>(now - lastFrameMs_) / 1000.0f);
    lastFrameMs_ = now;
    if (dt < 0.001f) dt = 0.001f;
    if (dt > 0.05f) dt = 0.05f;

    continuousTimer_ += dt;
    lilt::Scheduler::step(dt);

    if ((activeScreen_ == ActiveScreen::VerticalSimple || activeScreen_ == ActiveScreen::VerticalDetailed) &&
        !vertCache_.options.empty() && vertCache_.selectedIndex < vertCache_.options.size()) {
        int maxWidth = Canvas.width() - 30;
        const std::string& curText = vertCache_.options[vertCache_.selectedIndex];
        int textW = Canvas.textWidth(curText.c_str());
        float overflow = static_cast<float>(textW - maxWidth);
        marquee_.update(dt, overflow > 0.0f ? (overflow + lilt::Marquee::GAP) : 0.0f, true);
    }
}

void CardputerView::animateFrame() {
    stepClockAndAnimations();
    renderFrame(true);
}

void CardputerView::triggerTransition(int direction) {
    if (direction == 2) {
        // Sheet rise from bottom
        screenOffsetX_.jump(0.0f);
        screenOffsetY_.jump(105.0f);
        screenOffsetY_.set(0.0f);
        cursor_.leap();
    } else if (direction > 0) {
        // SlideLeft: new screen enters from right
        screenOffsetY_.jump(0.0f);
        screenOffsetX_.jump(160.0f);
        screenOffsetX_.set(0.0f);
        cursor_.leap();
    } else if (direction < 0) {
        // SlideRight: returning screen enters from left 1/3
        screenOffsetY_.jump(0.0f);
        screenOffsetX_.jump(-80.0f);
        screenOffsetX_.set(0.0f);
        cursor_.leap();
    }
}

void CardputerView::triggerPressFeedback() {
    cursor_.triggerPressRelease();
}

void CardputerView::triggerNudge(float dx, float dy) {
    cursor_.nudge(dx, dy);
    if (dx != 0.0f) {
        cardOffsetX_.bump(dx * 0.8f);
    }
}

void CardputerView::triggerBoundaryBump(int dir) {
    float push = static_cast<float>(dir) * -10.0f;
    for (size_t i = 0; i < MAX_WAVE_ROWS; ++i) {
        waveSprings_[i] = {
            lilt::Springs::Default.response * (1.0f + 0.12f * static_cast<float>(i)),
            lilt::Springs::Default.damping,
            false
        };
        rowOffsets_[i].setSpring(&waveSprings_[i]);
        rowOffsets_[i].bump(push);
    }
    cursor_.nudge(0.0f, static_cast<float>(dir) * 3.0f);
}

void CardputerView::triggerErrorShake() {
    errorShakeX_.kick(-260.0f);
    cursor_.nudge(-8.0f, 0.0f);
}

void CardputerView::playQuickFeedback(uint16_t durationMs) {
    uint32_t start = millis();
    while (millis() - start < durationMs) {
        if (!isAnimating()) break;
        animateFrame();
        delay(2);
    }
}

void CardputerView::renderFrame(bool push) {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    ThemeStyle::drawBackground(Canvas, theme);

    switch (activeScreen_) {
        case ActiveScreen::Welcome:
            renderWelcome();
            break;
        case ActiveScreen::HorizontalIcons:
            renderHorizontalWithIcons();
            break;
        case ActiveScreen::HorizontalNoIcons:
            renderHorizontalWithoutIcons();
            break;
        case ActiveScreen::VerticalSimple:
            renderVerticalSimple();
            break;
        case ActiveScreen::VerticalDetailed:
            renderVerticalDetailed();
            break;
        case ActiveScreen::Value:
            renderValue();
            break;
        case ActiveScreen::SubMessage:
            renderSubMessage();
            break;
        case ActiveScreen::StringPrompt:
            renderStringPrompt();
            break;
        case ActiveScreen::Confirmation:
            renderConfirmation();
            break;
        case ActiveScreen::UsbKeyboard:
            renderUsbKeyboard();
            break;
        case ActiveScreen::None:
        default:
            break;
    }

    if (topBarCache_.valid && activeScreen_ != ActiveScreen::Welcome &&
        activeScreen_ != ActiveScreen::HorizontalIcons) {
        renderTopBar();
    }

    if (activeScreen_ == ActiveScreen::HorizontalIcons ||
        activeScreen_ == ActiveScreen::HorizontalNoIcons ||
        activeScreen_ == ActiveScreen::VerticalSimple ||
        activeScreen_ == ActiveScreen::VerticalDetailed ||
        activeScreen_ == ActiveScreen::Confirmation ||
        activeScreen_ == ActiveScreen::StringPrompt) {
        drawAnimatedCursor();
    }

    if (push) {
        pushCanvas();
    }
}

void CardputerView::drawAnimatedCursor() {
    float cx, cy, cw, ch;
    if (!cursor_.getRect(cx, cy, cw, ch)) return;
    int rx = roundPx(cx);
    int ry = roundPx(cy);
    int rw = roundPx(cw);
    int rh = roundPx(ch);
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    ThemeStyle::drawCursor(Canvas, theme, rx, ry, rw, rh);
}

void CardputerView::welcome(uint8_t defaultBrightness) {
    activeScreen_ = ActiveScreen::Welcome;
    topBarCache_.valid = false;
    cursor_.hide();
    continuousTimer_ = 0.0f;

    // Staggered entrance wave for welcome lines
    for (size_t i = 0; i < 5; ++i) {
        waveSprings_[i] = {
            lilt::Springs::Smooth.response * (1.0f + 0.18f * static_cast<float>(i)),
            lilt::Springs::Smooth.damping,
            false
        };
        rowOffsets_[i].setSpring(&waveSprings_[i]);
        rowOffsets_[i].jump(22.0f + static_cast<float>(i) * 10.0f);
        rowOffsets_[i].set(0.0f);
    }

    setBrightness(defaultBrightness);
    lastFrameMs_ = millis();
    renderFrame(true);
}

void CardputerView::renderWelcome() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    int ox = roundPx(screenOffsetX_.get());
    int oy = roundPx(screenOffsetY_.get());

    ThemeStyle::drawPanel(Canvas, theme, 10 + ox, 10 + oy, Canvas.width() - 20, Canvas.height() - 20, true, true);

    std::string title = "Password Manager";
    Canvas.setTextColor(pal.textOnCard);
    Canvas.setTextSize(2);
    Canvas.setCursor(getCenterOffset(title) + ox, 28 + oy + roundPx(rowOffsets_[0].get()));
    Canvas.printf(title.c_str());

    Canvas.setTextSize(1.2);
    Canvas.setTextColor(theme == ThemeEnum::RetroPixel ? pal.accent2 : pal.primary);

    std::string text1 = "Original: geo-tp";
    Canvas.setCursor(getCenterOffset(text1) + ox, 52 + oy + roundPx(rowOffsets_[1].get()));
    Canvas.printf(text1.c_str());

    std::string text2 = "Fork: nongxl";
    Canvas.setCursor(getCenterOffset(text2) + ox, 67 + oy + roundPx(rowOffsets_[2].get()));
    Canvas.printf(text2.c_str());

    std::string text3 = "Version 1.0";
    Canvas.setCursor(getCenterOffset(text3) + ox, 86 + oy + roundPx(rowOffsets_[3].get()));
    Canvas.setTextColor(pal.textMuted);
    Canvas.printf(text3.c_str());

    // Breathing pulse on "Press any key"
    float pulse = 0.5f + 0.5f * sinf(continuousTimer_ * 4.2f);
    uint16_t promptColor = (pulse > 0.35f) ? (theme == ThemeEnum::RetroPixel ? pal.accent2 : pal.primary) : pal.textOnCard;
    Canvas.setTextColor(promptColor);
    std::string text4 = I18n::tr("Press any key");
    Canvas.setCursor(getCenterOffset(text4) + ox, 109 + oy + roundPx(rowOffsets_[4].get() + (pulse - 0.5f) * 2.0f));
    Canvas.setTextSize(1.4);
    Canvas.printf(text4.c_str());
    Canvas.setTextSize(TEXT_MEDIUM);
}

void CardputerView::topBar(const std::string& title, bool submenu, bool searchBar, bool showBattery) {
    if (topBarCache_.valid && topBarCache_.title != title) {
        topBarTitleX_.shift(16.0f);
    }
    IME& ime = IME::getInstance();
    bool imeAct = ime.active();
    if (imeAct != prevImeActive_) {
        imeBadgePop_.jump(0.0f);
        imeBadgePop_.set(1.0f);
        prevImeActive_ = imeAct;
    }

    topBarCache_.valid = true;
    topBarCache_.title = title;
    topBarCache_.submenu = submenu;
    topBarCache_.searchBar = searchBar;
    topBarCache_.showBattery = showBattery;

    if (activeScreen_ == ActiveScreen::None) {
        clearTopBar();
        renderTopBar();
    }
}

void CardputerView::renderTopBar() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    clearTopBar();

    if (theme == ThemeEnum::TacticalHud) {
        Canvas.fillRect(0, 0, Canvas.width(), TOP_BAR_HEIGHT - 2, pal.surface);
        ThemeStyle::drawHazardStripes(Canvas, Canvas.width() - 54, 4, 18, 6, pal.primary, pal.surface);
    } else if (theme == ThemeEnum::RetroPixel) {
        Canvas.fillRect(0, 0, Canvas.width(), TOP_BAR_HEIGHT - 2, pal.bg);
    }
    Canvas.drawFastHLine(0, TOP_BAR_HEIGHT - 2, Canvas.width(), pal.borderSubtle);

    uint8_t marginX = 4;
    uint8_t marginY = 14;
    int offsetX;
    int titleShift = roundPx(topBarTitleX_.get());
    int screenShift = roundPx(screenOffsetX_.get() * 0.15f);

    Canvas.setTextSize(TEXT_MEDIUM);

    if (topBarCache_.submenu) {
        drawSubMenuReturn(marginX + 3 + screenShift, marginY);
    }

    if (topBarCache_.searchBar) {
        Canvas.setTextColor(pal.textOnBg);

        int indicatorX = topBarCache_.submenu ? 36 : 22;
        int indicatorY = marginY;
        int minTextX = topBarCache_.submenu ? 56 : 42;
        int maxTextRight = Canvas.width() - 34;
        int maxWidth = maxTextRight - minTextX;

        std::string searchQuery = topBarCache_.title.empty() ? I18n::tr("Type to search") : truncateStringToWidth(topBarCache_.title, maxWidth);
        drawSearchIcon(Canvas.width() - 20, marginY - 2, 10, pal.primary);

        int textWidth = Canvas.textWidth(searchQuery.c_str());
        offsetX = minTextX + (maxWidth - textWidth) / 2;
        if (offsetX < minTextX) {
            offsetX = minTextX;
        }

        Canvas.setCursor(offsetX + titleShift, marginY);
        Canvas.printf(searchQuery.c_str());

        IME& ime = IME::getInstance();
        Canvas.setTextSize(TEXT_MEDIUM);
        if (ime.active()) {
            Canvas.setTextColor(pal.primary);
            const char* indicator = (ime.scheme() == IME::WUBI) ? "[五]" :
                                   (ime.scheme() == IME::PINYIN) ? "[拼]" : "[双]";
            Canvas.drawString(indicator, indicatorX, indicatorY);
            int barW = roundPx(20.0f * imeBadgePop_.get());
            if (barW > 1) {
                Canvas.fillRect(indicatorX - barW / 2, indicatorY + 8, barW, 2, pal.primary);
            }
        } else {
            Canvas.setTextColor(pal.textMuted);
            Canvas.drawString("[EN]", indicatorX, indicatorY);
        }
    } else {
        Canvas.setTextColor(pal.textOnBg);
        Canvas.setTextSize(TEXT_WIDE);

        int maxWidth = topBarCache_.submenu ? 190 : 220;
        if (topBarCache_.showBattery) {
            maxWidth = topBarCache_.submenu ? 150 : 180;
        }

        std::string truncatedTitle = truncateStringToWidth(topBarCache_.title, maxWidth);
        int textWidth = Canvas.textWidth(truncatedTitle.c_str());
        offsetX = (Canvas.width() - textWidth) / 2;

        if (topBarCache_.showBattery && (offsetX + textWidth > 204)) {
            offsetX = 204 - textWidth;
        }
        if (topBarCache_.submenu && offsetX < 25) {
            offsetX = 25;
        }
        Canvas.setCursor(offsetX + titleShift, marginY);
        Canvas.printf(truncatedTitle.c_str());
    }

    if (topBarCache_.showBattery) {
        int bx = Canvas.width() - 5 - 24 - 2;
        int by = (TOP_BAR_HEIGHT - 11) / 2;
        ThemeStyle::drawBattery(Canvas, theme, bx, by, getFilteredBatteryLevel());
        if (audioStatusIcon_ != AudioStatusIcon::None) {
            ThemeStyle::drawAudioStatusIcon(Canvas, theme, bx - 16, by, audioStatusIcon_, audioStatusBlinkOn_);
        }
    } else if (audioStatusIcon_ != AudioStatusIcon::None) {
        int bx = Canvas.width() - 18;
        int by = (TOP_BAR_HEIGHT - 11) / 2;
        ThemeStyle::drawAudioStatusIcon(Canvas, theme, bx, by, audioStatusIcon_, audioStatusBlinkOn_);
    }
}

void CardputerView::horizontalSelection(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    const std::string& description1,
    const std::string& description2,
    const std::vector<std::string>& icons) {

    int dir = 0;
    if (prevHorizIndex_ >= 0 && !options.empty() && prevHorizIndex_ != static_cast<int>(selectedIndex)) {
        int n = static_cast<int>(options.size());
        if ((prevHorizIndex_ + 1) % n == static_cast<int>(selectedIndex)) {
            dir = 1;
        } else if ((prevHorizIndex_ - 1 + n) % n == static_cast<int>(selectedIndex)) {
            dir = -1;
        } else {
            dir = (static_cast<int>(selectedIndex) > prevHorizIndex_) ? 1 : -1;
        }
    }
    prevHorizIndex_ = static_cast<int>(selectedIndex);

    uint16_t oldSelected = horizCache_.selectedIndex;
    horizCache_.options = options;
    horizCache_.description1 = description1;
    horizCache_.description2 = description2;
    horizCache_.icons = icons;

    if (dir != 0) {
        horizCache_.prevSelectedIndex = oldSelected;
        horizCache_.hasExiting = true;
        horizCache_.slideDir = dir;
        cardOffsetX_.jump(static_cast<float>(dir) * 240.0f);
        cardOffsetX_.set(0.0f);
        cursor_.nudge(static_cast<float>(dir) * 5.0f, 0.0f);
    } else {
        horizCache_.hasExiting = false;
        horizCache_.slideDir = 0;
    }
    horizCache_.selectedIndex = selectedIndex;

    if (icons.empty()) {
        horizontalSelectionWithoutIcons(options, selectedIndex, description1, description2);
    } else {
        horizontalSelectionWithIcons(options, selectedIndex, icons);
    }

    // ChipSpring page indicator target
    if (!options.empty()) {
        int count = static_cast<int>(options.size());
        int totalW = count * 10 - 4;
        int startX = (Canvas.width() - totalW) / 2;
        chipIndicatorX_.set(static_cast<float>(startX + static_cast<int>(selectedIndex) * 10));
    }

    lastFrameMs_ = millis();
    renderFrame(true);
}

void CardputerView::horizontalSelectionWithIcons(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    const std::vector<std::string>& icons) {
    activeScreen_ = ActiveScreen::HorizontalIcons;
    cursor_.moveTo(38.0f, 24.0f, 164.0f, 88.0f);
}

ThemeIconKind CardputerView::resolveIconKind(const std::string& name) {
    if (name == I18n::tr("Create Vault")) return ThemeIconKind::CreateVault;
    if (name == I18n::tr("Open Vault"))   return ThemeIconKind::OpenVault;
    if (name == I18n::tr("SD Vault") || name == I18n::tr("Export to SD")) return ThemeIconKind::SdCard;
    if (name == I18n::tr("NVS Vault"))    return ThemeIconKind::NvsVault;
    if (name == I18n::tr("Import CSV"))   return ThemeIconKind::ImportCsv;
    if (name == I18n::tr("Keyboard"))     return ThemeIconKind::Keyboard;
    if (name == I18n::tr("Recorder"))     return ThemeIconKind::Recorder;
    if (name == I18n::tr("Settings"))     return ThemeIconKind::Settings;
    if (name == I18n::tr("New Password")) return ThemeIconKind::NewPassword;
    if (name == I18n::tr("Del Password")) return ThemeIconKind::DelPassword;
    return ThemeIconKind::MyPasswords;
}

void CardputerView::drawHorizontalIconByName(const std::string& name, int ox, int sy) {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    ThemeStyle::drawIcon(Canvas, theme, resolveIconKind(name), 120 + ox, 52 + sy);
}

void CardputerView::drawHorizontalCard(ThemeEnum theme, const std::string& name, int index, int total,
                                       int cardX, int cardY, int cardW, int cardH, bool isCenter) {
    const auto& pal = ThemeStyle::getPalette(theme);
    ThemeStyle::drawPanel(Canvas, theme, cardX, cardY, cardW, cardH, isCenter, isCenter);

    char numBuf[12];
    snprintf(numBuf, sizeof(numBuf), "%02d", index + 1);
    auto oldDatum = Canvas.getTextDatum();

    if (!isCenter) {
        // Side peek card: compact number & short title
        Canvas.setClipRect(cardX + 3, cardY + 3, cardW - 6, cardH - 6);
        Canvas.setFont(&fonts::Font0);
        Canvas.setTextSize(1.0);
        Canvas.setTextColor(pal.textMuted);
        Canvas.setTextDatum(middle_center);
        Canvas.drawString(numBuf, cardX + cardW / 2, cardY + cardH / 2 - 8);
        Canvas.setFont(&fonts::efontCN_14);
        Canvas.drawString(truncateStringToWidth(name, cardW - 8).c_str(), cardX + cardW / 2, cardY + cardH / 2 + 8);
        Canvas.setTextDatum(oldDatum);
        Canvas.clearClipRect();
        return;
    }

    Canvas.setClipRect(cardX + 4, cardY + 4, cardW - 8, cardH - 8);
    int midX = cardX + cardW / 2;
    ThemeIconKind iconKind = resolveIconKind(name);

    uint16_t prefixColor = pal.primary;
    uint16_t titleColor = pal.textOnCard;
    if (theme == ThemeEnum::CrtTerminal) {
        prefixColor = pal.borderSubtle;
        titleColor = pal.primary;
    } else if (theme == ThemeEnum::RetroPixel) {
        prefixColor = pal.accent2;
    }

    std::string prefix = std::string(numBuf) + " / ";
    Canvas.setTextDatum(top_left);
    Canvas.setTextSize(1.0);
    Canvas.setTextColor(prefixColor);
    Canvas.drawString(prefix.c_str(), cardX + 10, cardY + 10);

    int prefixW = Canvas.textWidth(prefix.c_str());
    std::string title = truncateStringToWidth(name, cardW - 20 - prefixW);
    Canvas.setTextColor(titleColor);
    Canvas.drawString(title.c_str(), cardX + 10 + prefixW, cardY + 10);

    ThemeStyle::drawIcon(Canvas, theme, iconKind, midX, cardY + 56);

    Canvas.setTextDatum(oldDatum);
    Canvas.clearClipRect();
}

void CardputerView::renderHorizontalWithIcons() {
    if (horizCache_.options.empty()) return;
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    const auto& options = horizCache_.options;
    int count = static_cast<int>(options.size());
    int sel = static_cast<int>(horizCache_.selectedIndex);

    int sx = roundPx(screenOffsetX_.get());
    int sy = roundPx(screenOffsetY_.get());
    int cx = roundPx(cardOffsetX_.get());
    auto oldDatum = Canvas.getTextDatum();

    // 1. Unified 21px themed header bar (y = 0..20)
    int topY = sy;
    if (theme == ThemeEnum::TacticalHud) {
        Canvas.fillRect(0, topY, Canvas.width(), 20, pal.surface);
        ThemeStyle::drawHazardStripes(Canvas, 136, topY + 5, 32, 8, pal.primary, pal.surface);
    } else if (theme == ThemeEnum::RetroPixel) {
        Canvas.fillRect(0, topY, Canvas.width(), 20, pal.bg);
    }
    Canvas.drawFastHLine(0, topY + 20, Canvas.width(), pal.borderSubtle);

    std::string headerText = topBarCache_.title;
    if (headerText.empty()) {
        switch (theme) {
            case ThemeEnum::ColdWallet:  headerText = "VAULT // AES-256"; break;
            case ThemeEnum::CrtTerminal: headerText = "[SYS: VAULT_V1]"; break;
            case ThemeEnum::RetroPixel:  headerText = "VAULT"; break;
            case ThemeEnum::TacticalHud: headerText = "CONFIDENTIAL"; break;
        }
    }

    Canvas.setFont(&fonts::Font0);
    Canvas.setTextSize(1.0);
    if (theme == ThemeEnum::RetroPixel) {
        Canvas.setTextDatum(middle_center);
        Canvas.setTextColor(pal.primary);
        Canvas.drawString(("* " + headerText + " *").c_str(), 120 + sx, topY + 10);
    } else {
        Canvas.setTextDatum(middle_left);
        Canvas.setTextColor(theme == ThemeEnum::CrtTerminal ? pal.primary : pal.textMuted);
        Canvas.drawString(headerText.c_str(), 8 + sx, topY + 10);
    }
    Canvas.setFont(&fonts::efontCN_14);

    // Top-right battery + lock status
    bool isLocked = GlobalState::getInstance().getVaultIsLocked();
    ThemeStyle::drawBattery(Canvas, theme, Canvas.width() - 40 + sx, topY + 4, getFilteredBatteryLevel());
    ThemeStyle::drawMiniLock(Canvas, theme, Canvas.width() - 13 + sx, topY + 5, isLocked);

    // 2. Carousel area (y = 24..112)
    const int cardY = 24 + sy;
    const int cardW = 164;
    const int cardH = 88;
    const int centerX = 38;
    const int sideW = 30;
    const int sideH = 68;
    const int sideY = cardY + (cardH - sideH) / 2;

    Canvas.setClipRect(0, 22, Canvas.width(), 92);

    int prevIdx = (sel - 1 + count) % count;
    int nextIdx = (sel + 1) % count;

    if (count > 1) {
        drawHorizontalCard(theme, options[prevIdx], prevIdx, count, 2 + sx + cx / 4, sideY, sideW, sideH, false);
        drawHorizontalCard(theme, options[nextIdx], nextIdx, count, Canvas.width() - sideW - 2 + sx + cx / 4, sideY, sideW, sideH, false);
    }

    // Exiting card slides out during transition
    if (horizCache_.hasExiting && horizCache_.slideDir != 0 && !cardOffsetX_.settled() &&
        horizCache_.prevSelectedIndex < options.size()) {
        int outX = centerX + sx + cx - horizCache_.slideDir * 240;
        drawHorizontalCard(theme, options[horizCache_.prevSelectedIndex],
                           static_cast<int>(horizCache_.prevSelectedIndex), count, outX, cardY, cardW, cardH, true);
    }

    // Main center hero card
    drawHorizontalCard(theme, options[sel], sel, count, centerX + sx + cx, cardY, cardW, cardH, true);

    // Side navigation arrows for RetroPixel & TacticalHud
    if (count > 1 && (theme == ThemeEnum::RetroPixel || theme == ThemeEnum::TacticalHud)) {
        uint16_t arrowCol = (theme == ThemeEnum::RetroPixel) ? pal.primary : pal.textOnBg;
        Canvas.fillTriangle(26 + sx, 68 + sy, 33 + sx, 62 + sy, 33 + sx, 74 + sy, arrowCol);
        Canvas.fillTriangle(214 + sx, 68 + sy, 207 + sx, 62 + sy, 207 + sx, 74 + sy, arrowCol);
    }

    Canvas.clearClipRect();

    // 3. Footer hint + themed page indicator (y = 116..134)
    int footY = 124 + sy;
    Canvas.setFont(&fonts::Font0);
    Canvas.setTextSize(1.0);
    Canvas.setTextDatum(middle_left);
    Canvas.setTextColor(theme == ThemeEnum::CrtTerminal ? pal.borderSubtle : pal.textMuted);
    if (theme == ThemeEnum::CrtTerminal) {
        Canvas.drawString("< PREV  [ENTER] OPEN  NEXT >", 6 + sx, footY);
    } else if (theme == ThemeEnum::TacticalHud) {
        Canvas.drawString("< SEL >  [ENTER] ACCESS", 6 + sx, footY);
    } else {
        Canvas.drawString("</>:NAV  [OK]:OPEN", 8 + sx, footY);
    }

    if (count > 1) {
        int indStartX = Canvas.width() - (count * 10 + 26) + sx;
        if (theme == ThemeEnum::CrtTerminal || theme == ThemeEnum::TacticalHud) {
            for (int i = 0; i < count; ++i) {
                uint16_t c = (i == sel) ? (theme == ThemeEnum::TacticalHud ? pal.accent2 : pal.primary) : pal.borderSubtle;
                Canvas.fillRect(indStartX + i * 8, footY - 3, 6, 6, c);
            }
            char pageStr[12];
            snprintf(pageStr, sizeof(pageStr), "%d/%d", sel + 1, count);
            Canvas.setTextDatum(middle_right);
            Canvas.setTextColor(pal.textOnBg);
            Canvas.drawString(pageStr, Canvas.width() - 6 + sx, footY);
        } else {
            for (int i = 0; i < count; ++i) {
                uint16_t dotCol = (i == sel) ? pal.primary : pal.borderSubtle;
                Canvas.fillCircle(indStartX + i * 9 + 3, footY, 2, dotCol);
            }
            char pageStr[12];
            snprintf(pageStr, sizeof(pageStr), "%d/%d", sel + 1, count);
            Canvas.setTextDatum(middle_right);
            Canvas.setTextColor(pal.textOnBg);
            Canvas.drawString(pageStr, Canvas.width() - 6 + sx, footY);
        }
    }

    Canvas.setFont(&fonts::efontCN_14);
    Canvas.setTextDatum(oldDatum);
    Canvas.setTextColor(pal.textOnBg);
    Canvas.setTextSize(TEXT_MEDIUM);
}

void CardputerView::horizontalSelectionWithoutIcons(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    const std::string& description1,
    const std::string& description2) {
    activeScreen_ = ActiveScreen::HorizontalNoIcons;
    cursor_.moveTo(40.0f, 63.0f, static_cast<float>(Canvas.width() - 80), 35.0f);
}

void CardputerView::renderHorizontalWithoutIcons() {
    if (horizCache_.options.empty()) return;
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    int sx = roundPx(screenOffsetX_.get());
    int sy = roundPx(screenOffsetY_.get());
    int cx = roundPx(cardOffsetX_.get());

    Canvas.setClipRect(0, TOP_BAR_HEIGHT - 5, Canvas.width(), Canvas.height() - (TOP_BAR_HEIGHT - 5));

    ThemeStyle::drawPanel(Canvas, theme, 10 + sx, 35 + sy, Canvas.width() - 20, 90, false, false);

    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(theme == ThemeEnum::RetroPixel ? pal.accent2 : pal.primary);
    Canvas.setCursor(getCenterOffset(horizCache_.description1) + sx, 48 + sy);
    Canvas.printf(horizCache_.description1.c_str());
    Canvas.setTextColor(pal.textMuted);
    Canvas.setCursor(getCenterOffset(horizCache_.description2) + sx, 113 + sy);
    Canvas.printf(horizCache_.description2.c_str());

    ThemeStyle::drawListRow(Canvas, theme, 40 + sx, 63 + sy, Canvas.width() - 80, 35, true);

    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(pal.textOnPrimary);
    Canvas.setCursor(getCenterOffset(horizCache_.options[horizCache_.selectedIndex]) + sx + cx, 80 + sy);
    Canvas.printf(horizCache_.options[horizCache_.selectedIndex].c_str());

    Canvas.setTextColor(pal.textOnCard);
    Canvas.setCursor(20 + sx, 78 + sy);
    Canvas.printf("<");
    Canvas.setCursor(Canvas.width() - 27 + sx, 78 + sy);
    Canvas.printf(">");

    Canvas.clearClipRect();
    Canvas.setTextColor(pal.textOnBg);
    Canvas.setTextSize(TEXT_MEDIUM);
}

void CardputerView::verticalSelection(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    size_t visibleRows,
    const std::vector<std::string>& optionLabels,
    const std::vector<std::string>& shortcuts,
    bool visibleMention) {

    IME& ime = IME::getInstance();
    bool composing = ime.active() && ime.composing();
    if (composing != prevImeComposing_) {
        imeSheetY_.set(composing ? 0.0f : 45.0f);
        prevImeComposing_ = composing;
    }

    size_t prevScrollTop = vertCache_.scrollTop;
    bool listChanged = (prevVertCount_ != options.size());
    int prevIdx = prevVertIndex_;

    vertCache_.options = options;
    vertCache_.selectedIndex = selectedIndex;
    vertCache_.visibleRows = visibleRows;
    vertCache_.optionLabels = optionLabels;
    vertCache_.shortcuts = shortcuts;
    vertCache_.visibleMention = visibleMention;

    if (options.empty()) {
        vertCache_.scrollTop = 0;
        prevVertIndex_ = -1;
        prevVertCount_ = 0;
        prevVertSelectedText_.clear();
        activeScreen_ = optionLabels.empty() ? ActiveScreen::VerticalSimple : ActiveScreen::VerticalDetailed;
        cursor_.hide();
        lastFrameMs_ = millis();
        renderFrame(true);
        return;
    }

    // Continuous smooth viewport tracking (like lilt Scroll.Reveal)
    if (listChanged || vertCache_.scrollTop >= options.size()) {
        vertCache_.scrollTop = (selectedIndex / visibleRows) * visibleRows;
    } else {
        if (selectedIndex < vertCache_.scrollTop) {
            vertCache_.scrollTop = selectedIndex;
        } else if (selectedIndex >= vertCache_.scrollTop + visibleRows) {
            vertCache_.scrollTop = selectedIndex - visibleRows + 1;
        }
    }
    if (options.size() > visibleRows && vertCache_.scrollTop > options.size() - visibleRows) {
        vertCache_.scrollTop = options.size() - visibleRows;
    }

    // Wave stagger on scroll change
    int scrollDeltaRows = static_cast<int>(vertCache_.scrollTop) - static_cast<int>(prevScrollTop);
    int focusRow = static_cast<int>(selectedIndex) - static_cast<int>(vertCache_.scrollTop);
    if (scrollDeltaRows != 0 && !listChanged) {
        float deltaPx = static_cast<float>(scrollDeltaRows) * 26.0f;
        for (size_t r = 0; r < visibleRows && r < MAX_WAVE_ROWS; ++r) {
            int k = std::abs(static_cast<int>(r) - focusRow);
            if (k >= static_cast<int>(MAX_WAVE_ROWS)) k = MAX_WAVE_ROWS - 1;
            waveSprings_[k] = {
                lilt::Springs::Default.response * (1.0f + 0.20f * static_cast<float>(k)),
                lilt::Springs::Default.damping,
                false
            };
            rowOffsets_[r].setSpring(&waveSprings_[k]);
            rowOffsets_[r].shift(deltaPx);
        }
    } else if (listChanged) {
        for (size_t r = 0; r < visibleRows && r < MAX_WAVE_ROWS; ++r) {
            waveSprings_[r] = {
                lilt::Springs::Default.response * (1.0f + 0.14f * static_cast<float>(r)),
                lilt::Springs::Default.damping,
                false
            };
            rowOffsets_[r].setSpring(&waveSprings_[r]);
            rowOffsets_[r].jump(14.0f + static_cast<float>(r) * 6.0f);
            rowOffsets_[r].set(0.0f);
        }
    }

    // Marquee reset when selected item changes
    const std::string& curSelText = options[selectedIndex];
    if (prevIdx != static_cast<int>(selectedIndex) || listChanged) {
        marquee_.reset();
    } else if (curSelText != prevVertSelectedText_) {
        // Same row, value changed (e.g. Settings left/right toggle)
        cardOffsetX_.shift(14.0f);
        cursor_.nudge(4.0f, 0.0f);
    }

    prevVertIndex_ = static_cast<int>(selectedIndex);
    prevVertCount_ = options.size();
    prevVertSelectedText_ = curSelText;

    // Update spring scrollbar target
    if (options.size() > visibleRows) {
        bool showIndexBadge = optionLabels.empty() && options.size() > 6;
        int trackY = TOP_BAR_HEIGHT + (showIndexBadge ? 16 : 2);
        int trackH = static_cast<int>(visibleRows) * 26 - (showIndexBadge ? 18 : 4);
        int thumbH = max(6, static_cast<int>(trackH * visibleRows / options.size()));
        int thumbY = trackY + (trackH - thumbH) * static_cast<int>(selectedIndex) / static_cast<int>(options.size() - 1);
        scrollThumbH_.set(static_cast<float>(thumbH));
        scrollThumbY_.set(static_cast<float>(thumbY));
    }

    if (!optionLabels.empty()) {
        verticalSelectionWithLabelsAndShortcuts(options, selectedIndex, visibleRows, optionLabels, shortcuts, visibleMention);
    } else {
        verticalSelectionSimple(options, selectedIndex, visibleRows);
    }

    lastFrameMs_ = millis();
    renderFrame(true);
}

void CardputerView::verticalSelectionSimple(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    size_t visibleRows) {
    activeScreen_ = ActiveScreen::VerticalSimple;
    int focusRow = static_cast<int>(selectedIndex) - static_cast<int>(vertCache_.scrollTop);
    if (focusRow >= 0 && focusRow < static_cast<int>(visibleRows)) {
        float ry = static_cast<float>(TOP_BAR_HEIGHT + focusRow * 26);
        float rw = static_cast<float>(Canvas.width() - (options.size() > 6 ? 19 : 13));
        cursor_.moveTo(static_cast<float>(DEFAULT_MARGIN), ry, rw, 22.0f);
    }
}

void CardputerView::renderVerticalSimple() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    int sx = roundPx(screenOffsetX_.get());
    int sy = roundPx(screenOffsetY_.get());

    if (vertCache_.options.empty()) {
        Canvas.setTextSize(TEXT_BIG);
        ThemeStyle::drawPanel(Canvas, theme, 48 + sx, 59 + sy, 142, 36, true, false);
        Canvas.setTextColor(pal.textOnCard);
        Canvas.drawCenterString(I18n::tr("No results").c_str(), 120 + sx, 70 + sy);
        Canvas.setTextSize(TEXT_MEDIUM);
        renderImeOverlay(92, 12, 22, 20);
        return;
    }

    size_t totalOptions = vertCache_.options.size();
    size_t startRow = vertCache_.scrollTop;
    bool showAlphaIndex = (totalOptions > 6);
    int rowW = Canvas.width() - (showAlphaIndex ? 19 : 13);

    Canvas.setClipRect(0, TOP_BAR_HEIGHT, Canvas.width(), Canvas.height() - TOP_BAR_HEIGHT);

    if (showAlphaIndex) {
        const int maxBottom = Canvas.height() - 2;
        const int headerH = 14;
        const int rowStep = 25;

        if (vertCache_.selectedIndex < startRow) {
            startRow = vertCache_.selectedIndex;
        }
        auto calcSelectedBottom = [&](size_t sRow) -> int {
            int y = TOP_BAR_HEIGHT;
            for (size_t idx = sRow; idx <= vertCache_.selectedIndex && idx < totalOptions; ++idx) {
                char cl = getInitialLetter(vertCache_.options[idx]);
                bool isHdr = (idx == 0 || cl != getInitialLetter(vertCache_.options[idx - 1]));
                if (isHdr) y += headerH;
                if (idx == vertCache_.selectedIndex) return y + 22;
                y += rowStep;
            }
            return y;
        };
        while (startRow < vertCache_.selectedIndex && calcSelectedBottom(startRow) > maxBottom) {
            ++startRow;
        }
        vertCache_.scrollTop = startRow;

        int curY = TOP_BAR_HEIGHT + sy;
        size_t i = 0;
        while (startRow + i < totalOptions && curY + 12 <= maxBottom) {
            size_t index = startRow + i;
            char curLetter = getInitialLetter(vertCache_.options[index]);
            bool isSectionStart = (index == 0 || curLetter != getInitialLetter(vertCache_.options[index - 1]));

            if (isSectionStart) {
                if (curY + headerH > maxBottom) break;
                char letterStr[2] = {curLetter, '\0'};
                Canvas.setFont(&fonts::Font0);
                Canvas.setTextSize(1.0);
                Canvas.setTextColor(pal.primary);
                auto oldDatum = Canvas.getTextDatum();
                Canvas.setTextDatum(middle_left);
                Canvas.drawString(letterStr, DEFAULT_MARGIN + 2 + sx, curY + 6);
                Canvas.setTextDatum(oldDatum);
                Canvas.drawFastHLine(DEFAULT_MARGIN + 14 + sx, curY + 6, rowW - 16, pal.borderSubtle);
                Canvas.setFont(&fonts::efontCN_14);
                curY += headerH;
            }

            if (curY + 22 > maxBottom) {
                break;
            }

            bool isSelected = (index == vertCache_.selectedIndex);
            int x = DEFAULT_MARGIN + sx;
            int rowWave = (i < MAX_WAVE_ROWS) ? roundPx(rowOffsets_[i].get()) : 0;
            int y = curY + rowWave;

            if (isSelected) {
                cursor_.moveTo(static_cast<float>(DEFAULT_MARGIN), static_cast<float>(curY), static_cast<float>(rowW), 22.0f);
            }

            drawRect(isSelected, static_cast<uint8_t>(x), static_cast<uint16_t>(y), rowW, 22, 0);

            Canvas.setTextSize(TEXT_LARGE);
            Canvas.setTextColor(isSelected ? pal.textOnPrimary : pal.textOnCard);
            int textOffsetX = 10;
            int maxWidth = rowW - textOffsetX - 6;
            auto oldDatum = Canvas.getTextDatum();
            Canvas.setTextDatum(middle_left);
            if (isSelected) {
                int textX = x + textOffsetX;
                Canvas.setClipRect(textX, y, maxWidth, 22);
                Canvas.setTextWrap(false);
                int shift = roundPx(marquee_.offset());
                Canvas.drawString(vertCache_.options[index].c_str(), textX - shift, y + 11);
                Canvas.setClipRect(0, TOP_BAR_HEIGHT, Canvas.width(), Canvas.height() - TOP_BAR_HEIGHT);
            } else {
                Canvas.setTextWrap(false);
                std::string truncated = truncateStringToWidth(vertCache_.options[index], maxWidth);
                Canvas.drawString(truncated.c_str(), x + textOffsetX, y + 11);
            }
            Canvas.setTextDatum(oldDatum);

            curY += rowStep;
            ++i;
        }
    } else {
        size_t visibleRows = vertCache_.visibleRows;
        for (size_t i = 0; i < visibleRows; ++i) {
            size_t index = startRow + i;
            if (index >= totalOptions) break;

            bool isSelected = (index == vertCache_.selectedIndex);
            int x = DEFAULT_MARGIN + sx;
            int rowWave = (i < MAX_WAVE_ROWS) ? roundPx(rowOffsets_[i].get()) : 0;
            int y = TOP_BAR_HEIGHT + static_cast<int>(i * 26) + sy + rowWave;

            drawRect(isSelected, static_cast<uint8_t>(DEFAULT_MARGIN + sx), static_cast<uint16_t>(y), rowW, 22, 0);

            Canvas.setTextSize(TEXT_LARGE);
            Canvas.setTextColor(isSelected ? pal.textOnPrimary : pal.textOnCard);

            int maxWidth = rowW - 16;
            auto oldDatum = Canvas.getTextDatum();
            Canvas.setTextDatum(middle_left);
            if (isSelected) {
                int textX = x + 10;
                Canvas.setClipRect(textX, y, maxWidth, 22);
                Canvas.setTextWrap(false);
                int shift = roundPx(marquee_.offset());
                Canvas.drawString(vertCache_.options[index].c_str(), textX - shift, y + 11);
                Canvas.setClipRect(0, TOP_BAR_HEIGHT, Canvas.width(), Canvas.height() - TOP_BAR_HEIGHT);
            } else {
                Canvas.setTextWrap(false);
                std::string truncated = truncateStringToWidth(vertCache_.options[index], maxWidth);
                Canvas.drawString(truncated.c_str(), x + 10, y + 11);
            }
            Canvas.setTextDatum(oldDatum);
        }
    }

    if (totalOptions > vertCache_.visibleRows) {
        int trackX = Canvas.width() - (showAlphaIndex ? 9 : 6) + sx;
        if (showAlphaIndex) {
            char curBadge = getInitialLetter(vertCache_.options[vertCache_.selectedIndex]);
            char badgeStr[2] = {curBadge, '\0'};
            Canvas.fillRoundRect(trackX - 2, TOP_BAR_HEIGHT + 1 + sy, 10, 12, 2, pal.primary);
            auto oldDatum = Canvas.getTextDatum();
            Canvas.setTextDatum(middle_center);
            Canvas.setFont(&fonts::Font0);
            Canvas.setTextSize(1.0);
            Canvas.setTextColor(pal.textOnPrimary);
            Canvas.drawString(badgeStr, trackX + 3, TOP_BAR_HEIGHT + 7 + sy);
            Canvas.setFont(&fonts::efontCN_14);
            Canvas.setTextDatum(oldDatum);
        }
        int trackY = TOP_BAR_HEIGHT + (showAlphaIndex ? 16 : 2) + sy;
        int trackH = static_cast<int>(vertCache_.visibleRows) * 26 - (showAlphaIndex ? 18 : 4);
        Canvas.fillRect(trackX, trackY, 4, trackH, pal.surfaceAlt);
        Canvas.fillRect(trackX, roundPx(scrollThumbY_.get()) + sy, 4, roundPx(scrollThumbH_.get()), pal.primary);
    }

    Canvas.clearClipRect();
    renderImeOverlay(92, 12, 22, 20);
}

void CardputerView::verticalSelectionWithLabelsAndShortcuts(
    const std::vector<std::string>& options,
    uint16_t selectedIndex,
    size_t visibleRows,
    const std::vector<std::string>& optionLabels,
    const std::vector<std::string>& shortcuts,
    bool visibleMention) {
    activeScreen_ = ActiveScreen::VerticalDetailed;
    int focusRow = static_cast<int>(selectedIndex) - static_cast<int>(vertCache_.scrollTop);
    if (focusRow >= 0 && focusRow < static_cast<int>(visibleRows)) {
        float ry = static_cast<float>(TOP_BAR_HEIGHT + focusRow * 26);
        cursor_.moveTo(static_cast<float>(DEFAULT_MARGIN), ry, static_cast<float>(Canvas.width() - 13), 22.0f);
    }
}

void CardputerView::renderVerticalDetailed() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    int sx = roundPx(screenOffsetX_.get());
    int sy = roundPx(screenOffsetY_.get());

    if (vertCache_.options.empty()) {
        Canvas.setTextSize(TEXT_BIG);
        ThemeStyle::drawPanel(Canvas, theme, 48 + sx, 59 + sy, 142, 36, true, false);
        Canvas.setTextColor(pal.textOnCard);
        Canvas.drawCenterString(I18n::tr("No results").c_str(), 120 + sx, 70 + sy);
        Canvas.setTextSize(TEXT_MEDIUM);
        renderImeOverlay(92, 12, 22, 20);
        return;
    }

    size_t totalOptions = vertCache_.options.size();
    size_t startRow = vertCache_.scrollTop;
    size_t visibleRows = vertCache_.visibleRows;

    Canvas.setClipRect(0, TOP_BAR_HEIGHT, Canvas.width(), Canvas.height() - TOP_BAR_HEIGHT);

    for (size_t i = 0; i < visibleRows; ++i) {
        size_t index = startRow + i;
        if (index >= totalOptions) break;

        bool isSelected = (index == vertCache_.selectedIndex);
        int x = DEFAULT_MARGIN + sx;
        int rowWave = (i < MAX_WAVE_ROWS) ? roundPx(rowOffsets_[i].get()) : 0;
        int y = TOP_BAR_HEIGHT + static_cast<int>(i * 26) + sy + rowWave;

        drawRect(isSelected, static_cast<uint8_t>(DEFAULT_MARGIN + sx), static_cast<uint16_t>(y), Canvas.width() - 13, 22, 0);

        // Label badge
        Canvas.setTextSize(TEXT_SMALL);
        auto labelWidth = Canvas.textWidth(vertCache_.optionLabels[index].c_str());
        ThemeStyle::drawListRow(Canvas, theme, x, y, labelWidth + 16, 22, false);
        Canvas.setCursor(x + 8, y + 12);
        Canvas.setTextColor(theme == ThemeEnum::RetroPixel ? pal.textOnCard : pal.primary);
        Canvas.printf(vertCache_.optionLabels[index].c_str());

        // Main option value
        auto truncatedOption = truncateString(vertCache_.options[index], 16);
        const std::string& lbl = vertCache_.optionLabels[index];
        bool isPass = (lbl == "Pass" || lbl == "Password" || lbl == I18n::tr("Pass") || lbl == I18n::tr("Password"));
        if (isPass) {
            truncatedOption = std::string(truncatedOption.size(), '*');
        }

        int valShift = isSelected ? roundPx(cardOffsetX_.get()) : 0;
        Canvas.setTextSize(TEXT_WIDE);
        Canvas.setTextColor(isSelected ? pal.textOnPrimary : pal.textOnCard);
        if (isSelected && vertCache_.shortcuts.empty()) {
            Canvas.setCursor(labelWidth + 24 + sx + valShift, y + 12);
            Canvas.printf("< %s >", truncatedOption.c_str());
        } else {
            Canvas.setCursor(labelWidth + 28 + sx + valShift, y + 12);
            Canvas.printf(truncatedOption.c_str());
        }

        // Shortcut badge
        if (!vertCache_.shortcuts.empty() && index < vertCache_.shortcuts.size()) {
            ThemeStyle::drawListRow(Canvas, theme, Canvas.width() - 45 + sx, y, 40, 22, false);
            Canvas.setTextColor(pal.textOnCard);
            Canvas.setTextSize(TEXT_WIDE);
            Canvas.setCursor(Canvas.width() - 28 + sx, y + 12);
            Canvas.printf(vertCache_.shortcuts[index].c_str());
        }
    }

    if (totalOptions > visibleRows) {
        int trackX = Canvas.width() - 6 + sx;
        int trackY = TOP_BAR_HEIGHT + 2 + sy;
        int trackH = static_cast<int>(visibleRows) * 26 - 4;
        Canvas.fillRect(trackX, trackY, 4, trackH, pal.surfaceAlt);
        Canvas.fillRect(trackX, roundPx(scrollThumbY_.get()) + sy, 4, roundPx(scrollThumbH_.get()), pal.primary);
    }

    if (vertCache_.visibleMention) {
        Canvas.setTextSize(TEXT_WIDE);
        Canvas.setTextColor(theme == ThemeEnum::RetroPixel ? pal.primary : pal.textMuted);
        std::string mention = I18n::tr("Plug in USB as keyboard");
        Canvas.setCursor(getCenterOffset(mention) + sx, 122 + sy);
        Canvas.printf(mention.c_str());
    }

    Canvas.clearClipRect();
    renderImeOverlay(92, 12, 22, 20);
}

void CardputerView::renderImeOverlay(int baseY, int candStartX, int candStepX, int candOffsetY) {
    IME& ime = IME::getInstance();
    if (!(ime.active() && ime.composing())) return;

    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);

    int sheetOffset = roundPx(imeSheetY_.get());
    int y = baseY + sheetOffset;
    if (y >= Canvas.height()) return;

    Canvas.fillRect(0, y, Canvas.width(), Canvas.height() - y, pal.bg);
    Canvas.drawFastHLine(0, y, Canvas.width(), pal.borderSubtle);

    auto oldDatum = Canvas.getTextDatum();
    Canvas.setTextDatum(top_left);

    Canvas.setTextSize(TEXT_SMALL);
    Canvas.setTextColor(pal.primary);
    Canvas.drawString(("> " + std::string(ime.composition().c_str())).c_str(), candStartX, y + 1);

    auto& cands = ime.candidates();
    int startX = candStartX;
    for (size_t i = 0; i < cands.size(); i++) {
        Canvas.setTextColor(pal.textMuted);
        Canvas.drawString(std::to_string(i + 1).c_str(), startX, y + candOffsetY);

        Canvas.setTextColor(pal.textOnBg);
        Canvas.drawString(cands[i].c_str(), startX + 6, y + candOffsetY);

        startX += candStepX;
    }
    Canvas.setTextDatum(oldDatum);
}

void CardputerView::subMessage(std::string message, int delayMs) {
    activeScreen_ = ActiveScreen::SubMessage;
    cursor_.hide();

    subMsgCache_.message = message;
    if (containsIgnoreCase(message, "...") ||
        containsIgnoreCase(message, "Loading") ||
        containsIgnoreCase(message, "Saving") ||
        containsIgnoreCase(message, "Creating") ||
        containsIgnoreCase(message, "Verifying") ||
        containsIgnoreCase(message, "Encrypting") ||
        containsIgnoreCase(message, "Reading") ||
        containsIgnoreCase(message, "Send to USB") ||
        containsIgnoreCase(message, "加载") ||
        containsIgnoreCase(message, "保存") ||
        containsIgnoreCase(message, "创建") ||
        containsIgnoreCase(message, "验证") ||
        containsIgnoreCase(message, "加密") ||
        containsIgnoreCase(message, "读取") ||
        containsIgnoreCase(message, "发送")) {
        subMsgCache_.kind = SubMsgKind::Loading;
    } else if (containsIgnoreCase(message, "Success") ||
               containsIgnoreCase(message, "Imported") ||
               containsIgnoreCase(message, "Saved") ||
               containsIgnoreCase(message, "Exported") ||
               containsIgnoreCase(message, "updated") ||
               containsIgnoreCase(message, "created") ||
               containsIgnoreCase(message, "成功") ||
               containsIgnoreCase(message, "已保存") ||
               containsIgnoreCase(message, "已导入") ||
               containsIgnoreCase(message, "已导出") ||
               containsIgnoreCase(message, "已更新") ||
               containsIgnoreCase(message, "已创建")) {
        subMsgCache_.kind = SubMsgKind::Success;
        subMsgResult_.jump(0.0f);
        subMsgResult_.set(1.0f);
    } else if (containsIgnoreCase(message, "Invalid") ||
               containsIgnoreCase(message, "Wrong") ||
               containsIgnoreCase(message, "Failed") ||
               containsIgnoreCase(message, "not found") ||
               containsIgnoreCase(message, "Do not match") ||
               containsIgnoreCase(message, "No ") ||
               containsIgnoreCase(message, "space full") ||
               containsIgnoreCase(message, "is full") ||
               containsIgnoreCase(message, "OOM") ||
               containsIgnoreCase(message, "Can't") ||
               containsIgnoreCase(message, "Empty") ||
               containsIgnoreCase(message, "Not a") ||
               containsIgnoreCase(message, "错误") ||
               containsIgnoreCase(message, "失败") ||
               containsIgnoreCase(message, "未找到") ||
               containsIgnoreCase(message, "不匹配") ||
               containsIgnoreCase(message, "无效") ||
               containsIgnoreCase(message, "已满") ||
               containsIgnoreCase(message, "为空")) {
        subMsgCache_.kind = SubMsgKind::Error;
        errorShakeX_.kick(-260.0f);
        subMsgResult_.jump(0.0f);
        subMsgResult_.set(1.0f);
    } else {
        subMsgCache_.kind = SubMsgKind::Neutral;
    }

    // Sheet entrance only when delayMs > 0 (otherwise render centered immediately so card never stays cut off)
    screenOffsetX_.jump(0.0f);
    if (delayMs > 0) {
        screenOffsetY_.jump(40.0f);
        screenOffsetY_.set(0.0f);
    } else {
        screenOffsetY_.jump(0.0f);
    }
    continuousTimer_ = 0.0f;

    lastFrameMs_ = millis();
    renderFrame(true);

    if (delayMs > 0) {
        uint32_t start = millis();
        while (static_cast<int>(millis() - start) < delayMs) {
            M5Cardputer.update();
            if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
                break;
            }
            if (M5Cardputer.BtnA.wasPressed()) {
                break;
            }
            if (isAnimating()) {
                animateFrame();
            }
            delay(16);
        }
    }
}

void CardputerView::renderSubMessage() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    int sx = roundPx(screenOffsetX_.get() + errorShakeX_.get());
    int sy = roundPx(screenOffsetY_.get());

    Canvas.setClipRect(0, TOP_BAR_HEIGHT - 5, Canvas.width(), Canvas.height() - (TOP_BAR_HEIGHT - 5));
    ThemeStyle::drawPanel(Canvas, theme, 10 + sx, 35 + sy, Canvas.width() - 20, 90, true, false);

    int textY = (subMsgCache_.kind == SubMsgKind::Neutral) ? (80 + sy) : (68 + sy);
    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(pal.textOnCard);
    Canvas.setCursor(getCenterOffset(subMsgCache_.message) + sx, textY);
    Canvas.printf(subMsgCache_.message.c_str());

    int cx = 120 + sx;
    int cy = 98 + sy;
    if (subMsgCache_.kind == SubMsgKind::Loading) {
        uint16_t dotCol = (theme == ThemeEnum::RetroPixel) ? pal.accent2 : pal.primary;
        for (int i = -1; i <= 1; ++i) {
            float phase = (static_cast<float>(millis()) / 140.0f) - static_cast<float>(i) * 0.9f;
            int lift = roundPx(4.0f * fabsf(sinf(phase)));
            Canvas.fillCircle(cx + i * 9, cy - lift, 2, dotCol);
        }
    } else if (subMsgCache_.kind == SubMsgKind::Success) {
        int dy = roundPx((1.0f - subMsgResult_.get()) * 16.0f);
        Canvas.drawLine(cx - 5, cy + dy, cx - 1, cy + 4 + dy, pal.success);
        Canvas.drawLine(cx - 1, cy + 4 + dy, cx + 6, cy - 4 + dy, pal.success);
        Canvas.drawLine(cx - 5, cy + 1 + dy, cx - 1, cy + 5 + dy, pal.success);
        Canvas.drawLine(cx - 1, cy + 5 + dy, cx + 6, cy - 3 + dy, pal.success);
    } else if (subMsgCache_.kind == SubMsgKind::Error) {
        int dy = roundPx((1.0f - subMsgResult_.get()) * 16.0f);
        Canvas.drawLine(cx - 4, cy - 4 + dy, cx + 4, cy + 4 + dy, pal.danger);
        Canvas.drawLine(cx - 4, cy + 4 + dy, cx + 4, cy - 4 + dy, pal.danger);
    }

    Canvas.clearClipRect();
    Canvas.setTextSize(TEXT_MEDIUM);
}

void CardputerView::stringPrompt(std::string label, std::string value, bool backButton, size_t minLength) {
    activeScreen_ = ActiveScreen::StringPrompt;

    if (value != prevPromptValue_) {
        cardOffsetX_.bump(value.size() > prevPromptValue_.size() ? 3.0f : -3.0f);
        prevPromptValue_ = value;
    }

    float targetOkFill = (value.length() >= minLength) ? 1.0f : 0.0f;
    okFillProgress_.set(targetOkFill);

    IME& ime = IME::getInstance();
    bool composing = ime.active() && ime.composing();
    if (composing != prevImeComposing_) {
        imeSheetY_.set(composing ? 0.0f : 40.0f);
        prevImeComposing_ = composing;
    }

    promptCache_.label = label;
    promptCache_.value = value;
    promptCache_.backButton = backButton;
    promptCache_.minLength = minLength;

    if (!composing) {
        float xPos = backButton ? 135.0f : 110.0f;
        cursor_.moveTo(xPos - 30.0f, 95.0f, 80.0f, 20.0f);
    } else {
        cursor_.hide();
    }

    lastFrameMs_ = millis();
    renderFrame(true);
}

void CardputerView::renderStringPrompt() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    int sx = roundPx(screenOffsetX_.get() + errorShakeX_.get());
    int sy = roundPx(screenOffsetY_.get());

    Canvas.setClipRect(0, TOP_BAR_HEIGHT - 5, Canvas.width(), Canvas.height() - (TOP_BAR_HEIGHT - 5));

    ThemeStyle::drawPanel(Canvas, theme, 10 + sx, 35 + sy, Canvas.width() - 20, 90, false, false);

    // Description
    Canvas.setTextSize(TEXT_MEDIUM);
    Canvas.setTextColor(pal.textOnCard);
    Canvas.setCursor(getCenterOffset(promptCache_.label) + sx, 48 + sy);
    Canvas.printf(promptCache_.label.c_str());

    // IME indicator
    IME& ime = IME::getInstance();
    Canvas.setTextSize(TEXT_MEDIUM);
    if (ime.active()) {
        Canvas.setTextColor(theme == ThemeEnum::RetroPixel ? pal.accent2 : pal.primary);
        const char* indicator = (ime.scheme() == IME::WUBI) ? "[五]" :
                               (ime.scheme() == IME::PINYIN) ? "[拼]" : "[双]";
        Canvas.drawString(indicator, 208 + sx, 68 + sy);
    } else {
        Canvas.setTextColor(pal.textMuted);
        Canvas.drawString("[EN]", 208 + sx, 68 + sy);
    }

    // Safe UTF-8 truncation
    std::string truncatedInput;
    if (promptCache_.value.length() > 20) {
        size_t start = promptCache_.value.length() - 20;
        while (start < promptCache_.value.length() && ((promptCache_.value[start] & 0xC0) == 0x80)) {
            start++;
        }
        truncatedInput = promptCache_.value.substr(start);
    } else {
        truncatedInput = promptCache_.value;
    }

    // Input box with subtle bump
    int inputBump = roundPx(cardOffsetX_.get());
    Canvas.setTextSize(TEXT_MEDIUM_LARGE);
    Canvas.fillRoundRect(42 + sx, 62 + sy, 146, 25, (theme == ThemeEnum::CrtTerminal || theme == ThemeEnum::RetroPixel) ? 0 : DEFAULT_ROUND_RECT, pal.surfaceAlt);
    Canvas.drawRect(42 + sx, 62 + sy, 146, 25, pal.borderSubtle);
    Canvas.setTextColor(pal.textOnCard);
    Canvas.setCursor(51 + sx + inputBump, 71 + sy);
    Canvas.printf(truncatedInput.c_str());

    // Blinking input caret
    if (fmodf(continuousTimer_, 1.0f) < 0.55f) {
        int tw = Canvas.textWidth(truncatedInput.c_str());
        int caretX = 51 + sx + inputBump + tw + 2;
        if (caretX < 184 + sx) {
            Canvas.drawFastVLine(caretX, 68 + sy, 15, theme == ThemeEnum::RetroPixel ? pal.accent2 : pal.primary);
        }
    }

    // Candidate bar or OK/Back buttons
    if (ime.active() && ime.composing()) {
        int sheetY = 92 + sy + roundPx(imeSheetY_.get());
        Canvas.fillRect(12 + sx, sheetY, Canvas.width() - 24, 30, pal.bg);

        Canvas.setTextSize(TEXT_SMALL);
        Canvas.setTextColor(pal.primary);
        auto oldDatum = Canvas.getTextDatum();
        Canvas.setTextDatum(top_left);

        Canvas.drawString(("> " + std::string(ime.composition().c_str())).c_str(), 15 + sx, sheetY + 1);

        auto& cands = ime.candidates();
        int startX = 42 + sx;
        for (size_t i = 0; i < cands.size(); i++) {
            Canvas.setTextColor(pal.textMuted);
            Canvas.drawString(std::to_string(i + 1).c_str(), startX, sheetY + 15);
            Canvas.setTextColor(pal.textOnBg);
            Canvas.drawString(cands[i].c_str(), startX + 6, sheetY + 15);
            startX += 21;
        }
        Canvas.setTextDatum(oldDatum);
    } else {
        int xPos = 110;
        if (promptCache_.backButton) {
            ThemeStyle::drawListRow(Canvas, theme, 53 + sx, 95 + sy, 40, 20, false);
            Canvas.setTextColor(pal.textOnCard);
            Canvas.setTextSize(TEXT_MEDIUM);
            Canvas.setCursor(70 + sx, 100 + sy);
            Canvas.printf("<");
            xPos = 135;
        }

        // OK button with ChipSpring center-out fill progress
        ThemeStyle::drawListRow(Canvas, theme, xPos - 30 + sx, 95 + sy, 80, 20, false);
        float fill = okFillProgress_.get();
        bool okFilled = (fill > 0.5f);
        if (fill > 0.02f) {
            if (fill > 1.0f) fill = 1.0f;
            int fw = roundPx(80.0f * fill);
            int fx = (xPos - 30 + sx) + (80 - fw) / 2;
            Canvas.fillRect(fx, 95 + sy, fw, 20, pal.primary);
        }

        Canvas.setTextColor(okFilled ? pal.textOnPrimary : pal.textOnCard);
        Canvas.setTextSize(TEXT_MEDIUM);
        Canvas.setCursor(xPos + 5 + sx, 104 + sy);
        Canvas.printf("OK");
    }

    Canvas.clearClipRect();
}

void CardputerView::confirmationPrompt(std::string label) {
    activeScreen_ = ActiveScreen::Confirmation;
    confirmCache_.label = label;
    cursor_.moveTo(128.0f, 85.0f, 40.0f, 20.0f);
    lastFrameMs_ = millis();
    renderFrame(true);
}

void CardputerView::renderConfirmation() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    int sx = roundPx(screenOffsetX_.get() + errorShakeX_.get());
    int sy = roundPx(screenOffsetY_.get());

    Canvas.setClipRect(0, TOP_BAR_HEIGHT - 5, Canvas.width(), Canvas.height() - (TOP_BAR_HEIGHT - 5));

    ThemeStyle::drawPanel(Canvas, theme, 8 + sx, 35 + sy, Canvas.width() - 20, 90, false, false);

    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(pal.textOnCard);
    auto truncatedLabel = truncateString(confirmCache_.label, 24);
    Canvas.setCursor(getCenterOffset(truncatedLabel) + sx, 62 + sy);
    Canvas.printf(truncatedLabel.c_str());
    Canvas.setTextSize(TEXT_MEDIUM);

    // < button
    ThemeStyle::drawListRow(Canvas, theme, 65 + sx, 85 + sy, 40, 20, false);
    Canvas.setTextColor(pal.textOnCard);
    Canvas.setCursor(81 + sx, 96 + sy);
    Canvas.printf("<");

    // ok button
    ThemeStyle::drawListRow(Canvas, theme, 128 + sx, 85 + sy, 40, 20, true);
    Canvas.setTextColor(pal.textOnPrimary);
    Canvas.setCursor(142 + sx, 96 + sy);
    Canvas.printf("OK");

    Canvas.clearClipRect();
}

void CardputerView::value(std::string label, std::string val) {
    activeScreen_ = ActiveScreen::Value;
    cursor_.hide();
    valueCache_.label = label;
    valueCache_.val = val;

    rowOffsets_[0].setSpring(&lilt::Springs::Default);
    rowOffsets_[0].jump(24.0f);
    rowOffsets_[0].set(0.0f);

    rowOffsets_[1].setSpring(&lilt::Springs::Smooth);
    rowOffsets_[1].jump(18.0f);
    rowOffsets_[1].set(0.0f);

    lastFrameMs_ = millis();
    renderFrame(true);
}

void CardputerView::renderValue() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    int sx = roundPx(screenOffsetX_.get());
    int sy = roundPx(screenOffsetY_.get());
    int valYShift = roundPx(rowOffsets_[0].get());
    int btnYShift = roundPx(rowOffsets_[1].get());

    Canvas.setClipRect(0, TOP_BAR_HEIGHT - 5, Canvas.width(), Canvas.height() - (TOP_BAR_HEIGHT - 5));

    float textSize = TEXT_BIG;
    adjustTextSizeToFit(valueCache_.val, Canvas.width() - 40, textSize);

    auto x = getCenterOffset(valueCache_.val) + sx;
    auto y = 40 + sy + valYShift;
    auto biggerThanScreen = Canvas.textWidth(valueCache_.val.c_str()) > Canvas.width();

    if (!biggerThanScreen) {
        y = 60 + sy + valYShift;
        ThemeStyle::drawPanel(Canvas, theme, x - 9, y - 15, Canvas.textWidth(valueCache_.val.c_str()) + 18, 32, true, false);
        Canvas.setTextColor(pal.textOnCard);
    } else {
        Canvas.setTextColor(pal.textOnBg);
    }

    Canvas.setCursor(x, y);
    Canvas.printf(valueCache_.val.c_str());

    // Display "M" button
    Canvas.setTextSize(TEXT_MEDIUM);
    ThemeStyle::drawListRow(Canvas, theme, 15 + sx, 105 + sy + btnYShift, 18, 16, true);
    Canvas.setTextColor(pal.textOnPrimary);
    Canvas.setCursor(20 + sx, 114 + sy + btnYShift);
    Canvas.printf("m");

    Canvas.setCursor(38 + sx, 114 + sy + btnYShift);
    Canvas.setTextColor(pal.primary);
    Canvas.printf(I18n::tr("modify").c_str());

    // Display "OK" button
    ThemeStyle::drawListRow(Canvas, theme, 125 + sx, 105 + sy + btnYShift, 26, 16, true);
    Canvas.setTextColor(pal.textOnPrimary);
    Canvas.setCursor(130 + sx, 114 + sy + btnYShift);
    Canvas.printf("ok");

    Canvas.setCursor(156 + sx, 114 + sy + btnYShift);
    Canvas.setTextColor(pal.primary);
    Canvas.printf(I18n::tr("type").c_str());

    Canvas.clearClipRect();
    Canvas.setTextColor(pal.textOnBg);
}

void CardputerView::drawRect(bool selected, uint8_t margin, uint16_t startY, uint16_t sizeX, uint16_t sizeY, uint16_t stepY) {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    ThemeStyle::drawListRow(Canvas, theme, margin, startY + stepY, sizeX, sizeY, selected);
    Canvas.setTextColor(selected ? pal.textOnPrimary : pal.textOnCard);
}

void CardputerView::drawSubMenuReturn(uint8_t x, uint8_t y) {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    Canvas.setTextSize(TEXT_WIDE);
    Canvas.setTextColor(pal.primary);
    Canvas.setCursor(x, y);
    Canvas.printf("<");
}

void CardputerView::drawSearchIcon(int x, int y, int size, uint16_t color) {
    int radius = size / 2;
    int handleLength = size / 2;
    Canvas.drawCircle(x, y, radius, color);
    Canvas.drawLine(x + radius, y + radius, x + radius + handleLength, y + radius + handleLength, color);
}

void CardputerView::clearMainView(uint8_t offsetY) {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    Canvas.fillRect(0, TOP_BAR_HEIGHT - offsetY, Canvas.width(), Canvas.height(), pal.bg);
}

void CardputerView::clearTopBar() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    Canvas.fillRect(0, 0, Canvas.width(), TOP_BAR_HEIGHT, pal.bg);
}

void CardputerView::debug(const std::string& message) {
    Canvas.setTextSize(TEXT_MEDIUM);
    Canvas.fillScreen(TFT_BLACK);
    Canvas.setCursor(100, 10);
    Canvas.printf("DEBUG");
    Canvas.setCursor(10, 50);
    Canvas.printf(message.c_str());
    pushCanvas();
    delay(3000);
}

void CardputerView::setBrightness(uint16_t brightness) {
    Display->setBrightness(brightness);
}

uint8_t CardputerView::getBrightness() {
    return Display->getBrightness();
}

int CardputerView::getCenterOffset(const std::string& text, int screenWidth) {
    int textWidth = Canvas.textWidth(text.c_str());
    return (screenWidth - textWidth) / 2;
}

void CardputerView::drawNvsIcon(int x, int y, uint16_t color, size_t w, size_t h) {
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::NvsVault, x + (int)w / 2, y + (int)h / 2);
}

void CardputerView::drawVaultIcon(int x, int y, uint16_t color, size_t w, size_t h) {
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::OpenVault, x + (int)w / 2, y + (int)h / 2);
}

void CardputerView::drawSettingsIcon(int x, int y) {
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::Settings, x + 40, y + 40);
}

void CardputerView::drawFileIcon(int x, int y) {
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::CreateVault, x + 29, y + 36);
}

void CardputerView::drawSdCardIcon(int x, int y) {
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::SdCard, x + 30, y + 35);
}

void CardputerView::drawLockIcon(int x, int y, uint16_t color, size_t w, size_t h) {
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::MyPasswords, x, y - (int)h / 2);
}

void CardputerView::drawPlusIcon(int x, int y, uint16_t color) {
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::NewPassword, x, y);
}

void CardputerView::drawMinusIcon(int x, int y, uint16_t color) {
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::DelPassword, x, y);
}

std::string CardputerView::truncateString(const std::string& input, size_t maxLength) {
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
        textSize -= 0.01;
        Canvas.setTextSize(textSize);
    }
}

void CardputerView::drawCsvImportIcon(int x, int y) {
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::ImportCsv, x + 30, y + 35);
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
    ThemeStyle::drawIcon(Canvas, GlobalState::getInstance().getSelectedTheme(), ThemeIconKind::Keyboard, x + 30, y + 37);
}

void CardputerView::drawUsbKeyboardScreen(const std::string& typedText, char lastKey) {
    activeScreen_ = ActiveScreen::UsbKeyboard;
    cursor_.hide();

    if (typedText != prevUsbTypedText_) {
        cardOffsetX_.bump(-3.0f);
        prevUsbTypedText_ = typedText;
    }

    IME& ime = IME::getInstance();
    bool composing = ime.active() && ime.composing();
    if (composing != prevImeComposing_) {
        imeSheetY_.set(composing ? 0.0f : 30.0f);
        prevImeComposing_ = composing;
    }

    usbKbCache_.typedText = typedText;
    usbKbCache_.lastKey = lastKey;

    topBar(I18n::tr("Keyboard"), true, false, true);
    lastFrameMs_ = millis();
    renderFrame(true);
}

void CardputerView::renderUsbKeyboard() {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    int sx = roundPx(screenOffsetX_.get());
    int sy = roundPx(screenOffsetY_.get());
    int textBump = roundPx(cardOffsetX_.get());

    auto oldDatum = Canvas.getTextDatum();
    Canvas.setTextDatum(top_left);
    Canvas.setClipRect(0, TOP_BAR_HEIGHT, Canvas.width(), Canvas.height() - TOP_BAR_HEIGHT);

    Canvas.setTextSize(TEXT_SMALL);
    Canvas.setTextColor(pal.textMuted);
    Canvas.drawString(I18n::tr("Typed & Sent:").c_str(), 12 + sx, 42 + sy);

    Canvas.setTextSize(TEXT_MEDIUM);
    Canvas.setTextColor(pal.textOnBg);

    std::string line1 = "";
    std::string line2 = "";
    int curWidth = 0;
    size_t idx = 0;
    size_t len = usbKbCache_.typedText.length();
    int maxWidth = 216;

    while (idx < len && curWidth < maxWidth) {
        unsigned char c = usbKbCache_.typedText[idx];
        int charLen = 1;
        int charWidth = 6;
        if ((c & 0x80) != 0) {
            if ((c & 0xE0) == 0xC0) charLen = 2;
            else if ((c & 0xF0) == 0xE0) { charLen = 3; charWidth = 12; }
            else if ((c & 0xF8) == 0xF0) charLen = 4;
        }
        if (idx + charLen > len) break;
        if (curWidth + charWidth > maxWidth) break;

        line1 += usbKbCache_.typedText.substr(idx, charLen);
        curWidth += charWidth;
        idx += charLen;
    }

    curWidth = 0;
    while (idx < len && curWidth < maxWidth) {
        unsigned char c = usbKbCache_.typedText[idx];
        int charLen = 1;
        int charWidth = 6;
        if ((c & 0x80) != 0) {
            if ((c & 0xE0) == 0xC0) charLen = 2;
            else if ((c & 0xF0) == 0xE0) { charLen = 3; charWidth = 12; }
            else if ((c & 0xF8) == 0xF0) charLen = 4;
        }
        if (idx + charLen > len) break;

        if (curWidth + charWidth > (maxWidth - 12) && idx + charLen < len) {
            line2 += "...";
            break;
        }

        line2 += usbKbCache_.typedText.substr(idx, charLen);
        curWidth += charWidth;
        idx += charLen;
    }

    Canvas.drawString(line1.c_str(), 12 + sx + textBump, 55 + sy);
    if (!line2.empty()) {
        Canvas.drawString(line2.c_str(), 12 + sx + textBump, 70 + sy);
    }

    IME& ime = IME::getInstance();
    int curY = 92 + sy;
    Canvas.setTextSize(TEXT_MEDIUM);
    if (ime.active()) {
        Canvas.setTextColor(pal.primary);
        Canvas.drawString("[拼]", 12 + sx, curY);

        if (ime.composing()) {
            int sheetShift = roundPx(imeSheetY_.get());
            Canvas.setTextColor(pal.primary);
            Canvas.drawString(("> " + std::string(ime.composition().c_str())).c_str(), 42 + sx, curY + sheetShift);

            Canvas.setTextSize(TEXT_SMALL);
            auto& cands = ime.candidates();
            int startX = 12 + sx;
            for (size_t i = 0; i < cands.size(); i++) {
                Canvas.setTextColor(pal.textMuted);
                Canvas.drawString(std::to_string(i + 1).c_str(), startX, curY + 20 + sheetShift);
                Canvas.setTextColor(pal.textOnBg);
                Canvas.drawString(cands[i].c_str(), startX + 6, curY + 20 + sheetShift);
                startX += 22;
            }
        }
    } else {
        Canvas.setTextColor(pal.textMuted);
        Canvas.drawString("[EN]", 12 + sx, curY);
    }

    Canvas.clearClipRect();
    Canvas.setTextDatum(oldDatum);
}

void CardputerView::setAudioStatusIcon(uint8_t status, bool blinkOn) {
    if (status > static_cast<uint8_t>(AudioStatusIcon::PlayPaused)) {
        status = 0;
    }
    audioStatusIcon_ = static_cast<AudioStatusIcon>(status);
    audioStatusBlinkOn_ = blinkOn;
}

void CardputerView::drawRecorderScreen(const RecorderViewModel& vm) {
    ThemeEnum theme = GlobalState::getInstance().getSelectedTheme();
    const auto& pal = ThemeStyle::getPalette(theme);
    ThemeStyle::drawBackground(Canvas, theme);

    topBarCache_.valid = true;
    topBarCache_.title = I18n::tr("Recorder");
    topBarCache_.submenu = true;
    topBarCache_.searchBar = false;
    topBarCache_.showBattery = true;
    renderTopBar();

    auto formatMs = [](uint32_t ms, char* out, size_t outSize) {
        uint32_t totalSec = ms / 1000U;
        uint32_t mm = totalSec / 60U;
        uint32_t ss = totalSec % 60U;
        std::snprintf(out, outSize, "%02lu:%02lu",
                      static_cast<unsigned long>(mm),
                      static_cast<unsigned long>(ss));
    };

    const bool splitMode = (vm.state != RecorderViewModel::State::Idle);
    const auto* items = vm.items;
    const size_t count = items ? items->size() : 0;

    auto oldDatum = Canvas.getTextDatum();
    Canvas.setFont(&fonts::efontCN_14);

    if (count == 0 && !splitMode) {
        ThemeStyle::drawPanel(Canvas, theme, 16, 46, 208, 68, false, true);
        Canvas.setTextDatum(middle_center);
        Canvas.setTextColor(pal.textOnCard);
        Canvas.drawString(I18n::tr("No recordings").c_str(), 120, 72);
        Canvas.setTextColor(pal.primary);
        Canvas.drawString(I18n::tr("Press G0 to record").c_str(), 120, 96);
        Canvas.setTextDatum(oldDatum);
        pushCanvas();
        return;
    }

    // Top list area
    const size_t visibleRows = splitMode ? 2 : 4;
    const int listStartY = 32;
    const int rowH = splitMode ? 20 : 23;
    const int rowGap = splitMode ? 2 : 2;
    const int rowX = 6;
    const int rowW = 228;

    size_t focusIdx = (vm.state == RecorderViewModel::State::Recording || vm.state == RecorderViewModel::State::RecPaused)
                      ? vm.activeIndex : vm.selectedIndex;
    if (count > 0 && focusIdx >= count) focusIdx = count - 1;

    size_t scrollTop = 0;
    if (focusIdx >= visibleRows) {
        scrollTop = focusIdx - visibleRows + 1;
    }

    for (size_t r = 0; r < visibleRows; ++r) {
        size_t idx = scrollTop + r;
        if (idx >= count) break;
        const auto& item = (*items)[idx];
        const bool isSelected = (idx == focusIdx);
        const bool isActiveRow = splitMode && (idx == vm.activeIndex);
        int ry = listStartY + static_cast<int>(r) * (rowH + rowGap);

        ThemeStyle::drawListRow(Canvas, theme, rowX, ry, rowW, rowH, isSelected);

        uint16_t textCol = isSelected ? pal.textOnPrimary : pal.textOnCard;
        char idBuf[24];
        std::snprintf(idBuf, sizeof(idBuf), "#%03lu", static_cast<unsigned long>(item.id));
        char durBuf[16];
        uint32_t shownMs = (isActiveRow && (vm.state == RecorderViewModel::State::Recording || vm.state == RecorderViewModel::State::RecPaused))
                           ? vm.currentMs : item.durationMs;
        formatMs(shownMs, durBuf, sizeof(durBuf));

        Canvas.setTextDatum(middle_left);
        Canvas.setTextColor(textCol);
        Canvas.drawString(idBuf, rowX + 8, ry + rowH / 2 + 1);

        // Active status dot before duration
        if (isActiveRow) {
            uint16_t dotCol = (vm.state == RecorderViewModel::State::Recording || vm.state == RecorderViewModel::State::RecPaused)
                              ? pal.danger : pal.success;
            Canvas.fillCircle(rowX + 68, ry + rowH / 2, 3, dotCol);
        }

        Canvas.setTextDatum(middle_center);
        Canvas.setTextColor(textCol);
        Canvas.drawString(durBuf, rowX + rowW / 2 + 10, ry + rowH / 2 + 1);

        // Sync status badge (right column, reserved for PC sync/AI pipeline)
        Canvas.setTextDatum(middle_right);
        if (item.synced) {
            Canvas.setTextColor(isSelected ? pal.textOnPrimary : pal.success);
            Canvas.drawString("✓", rowX + rowW - 8, ry + rowH / 2 + 1);
        } else {
            Canvas.setTextColor(isSelected ? pal.textOnPrimary : pal.textMuted);
            Canvas.drawString("○", rowX + rowW - 8, ry + rowH / 2 + 1);
        }
    }

    // Bottom split visualization panel
    if (splitMode) {
        const int px = 6;
        const int py = 78;
        const int pw = 228;
        const int ph = 54;
        ThemeStyle::drawPanel(Canvas, theme, px, py, pw, ph, true, false);

        auto blend565 = [](uint16_t fg, uint16_t bg, uint8_t alpha) -> uint16_t {
            uint8_t fr = (fg >> 11) & 0x1F;
            uint8_t fg_g = (fg >> 5) & 0x3F;
            uint8_t fb = fg & 0x1F;
            uint8_t br = (bg >> 11) & 0x1F;
            uint8_t bg_g = (bg >> 5) & 0x3F;
            uint8_t bb = bg & 0x1F;
            uint8_t rr = static_cast<uint8_t>((fr * alpha + br * (255 - alpha)) / 255);
            uint8_t rg = static_cast<uint8_t>((fg_g * alpha + bg_g * (255 - alpha)) / 255);
            uint8_t rb = static_cast<uint8_t>((fb * alpha + bb * (255 - alpha)) / 255);
            return static_cast<uint16_t>((rr << 11) | (rg << 5) | rb);
        };

        const bool isRec = (vm.state == RecorderViewModel::State::Recording ||
                            vm.state == RecorderViewModel::State::RecPaused);
        const bool isPaused = (vm.state == RecorderViewModel::State::RecPaused ||
                               vm.state == RecorderViewModel::State::PlayPaused);

        const int barX = px + 8;
        const int barW = pw - 16;

        if (isRec) {
            // 1. Top visual: 24-band horizontal symmetric stereo-style FFT spectrum bars with peak caps
            const int specMidY = py + 12; // y = 90
            const int specMaxHalf = 8;    // spans py+4 .. py+20 (82..98)
            uint16_t barMainCol = isPaused ? pal.textMuted : pal.danger;
            uint16_t barSoftCol = isPaused ? pal.borderSubtle : blend565(pal.danger, pal.surface, 130);
            uint16_t peakCol = isPaused ? pal.borderSubtle : pal.textOnCard;

            // Subtle center axis
            for (int gx = barX; gx < barX + barW; gx += 4) {
                Canvas.drawPixel(gx, specMidY, pal.borderSubtle);
            }

            const size_t bands = (vm.spectrumBands && vm.spectrumCount > 0) ? vm.spectrumCount : 24;
            const int cellW = barW / static_cast<int>(bands);
            const int drawW = (cellW >= 4) ? (cellW - 2) : ((cellW >= 2) ? (cellW - 1) : 1);
            const int offsetX = barX + (barW - static_cast<int>(bands) * cellW) / 2;

            for (size_t b = 0; b < bands; ++b) {
                int bx = offsetX + static_cast<int>(b) * cellW;
                uint8_t val = (vm.spectrumBands && b < vm.spectrumCount) ? vm.spectrumBands[b] : 0;
                uint8_t peakVal = (vm.spectrumPeaks && b < vm.spectrumCount) ? vm.spectrumPeaks[b] : val;

                int halfH = (static_cast<int>(val) * specMaxHalf) / 100;
                if (halfH < 1) {
                    Canvas.fillRect(bx, specMidY, drawW, 1, barSoftCol);
                } else {
                    // Outer soft glow + brighter core for depth
                    Canvas.fillRect(bx, specMidY - halfH, drawW, halfH * 2 + 1, barSoftCol);
                    int coreH = (halfH > 1) ? (halfH - 1) : halfH;
                    Canvas.fillRect(bx, specMidY - coreH, drawW, coreH * 2 + 1, barMainCol);
                }

                // Peak hold caps (symmetric top & bottom)
                int peakH = (static_cast<int>(peakVal) * specMaxHalf) / 100;
                if (peakH > 1) {
                    Canvas.drawFastHLine(bx, specMidY - peakH - 1, drawW, peakCol);
                    Canvas.drawFastHLine(bx, specMidY + peakH + 1, drawW, peakCol);
                }
            }

            // 2. Middle visual: smooth continuous live waveform curve
            const int waveTop = py + 24;
            const int waveBot = py + 41;
            const int midY = (waveTop + waveBot) / 2;
            const int maxAmp = (waveBot - waveTop) / 2;
            uint16_t waveColor = isPaused ? pal.textMuted : pal.primary;
            uint16_t waveShade = blend565(waveColor, pal.surface, 85);

            for (int gx = barX; gx < barX + barW; gx += 4) {
                Canvas.drawPixel(gx, midY, pal.borderSubtle);
            }

            if (vm.wavePoints && vm.wavePointCount >= 2) {
                int prevX = barX;
                int prevY = midY - (static_cast<int>(vm.wavePoints[0]) * maxAmp) / 100;
                for (size_t i = 1; i < vm.wavePointCount; ++i) {
                    int curX = barX + static_cast<int>((i * static_cast<size_t>(barW)) / (vm.wavePointCount - 1));
                    int curY = midY - (static_cast<int>(vm.wavePoints[i]) * maxAmp) / 100;
                    if (curY < waveTop) curY = waveTop;
                    if (curY > waveBot) curY = waveBot;

                    Canvas.drawLine(prevX, prevY + 1, curX, curY + 1, waveShade);
                    Canvas.drawLine(prevX, prevY, curX, curY, waveColor);
                    prevX = curX;
                    prevY = curY;
                }
            } else {
                Canvas.drawFastHLine(barX, midY, barW, waveColor);
            }
        } else {
            // Playback: Adobe Audition-style full-track mirrored overview waveform
            const int waveTop = py + 5;
            const int waveBot = py + 41;
            const int midY = (waveTop + waveBot) / 2;
            const int maxHalf = (waveBot - waveTop) / 2;

            float ratio = 0.0f;
            if (vm.totalMs > 0) {
                ratio = static_cast<float>(vm.currentMs) / static_cast<float>(vm.totalMs);
            }
            if (ratio < 0.0f) ratio = 0.0f;
            if (ratio > 1.0f) ratio = 1.0f;
            int playheadX = barX + static_cast<int>(ratio * static_cast<float>(barW));

            uint16_t brightCol = (theme == ThemeEnum::CrtTerminal) ? pal.primary : pal.success;
            uint16_t brightCore = blend565(brightCol, pal.textOnCard, 80);
            uint16_t fadedCol = blend565(brightCol, pal.surface, 72);
            uint16_t fadedCore = blend565(brightCol, pal.surface, 105);

            // Center line
            Canvas.drawFastHLine(barX, midY, barW, pal.borderSubtle);

            if (vm.overviewWave && vm.overviewCount >= 2) {
                for (size_t i = 0; i < vm.overviewCount; ++i) {
                    int wx = barX + static_cast<int>((i * static_cast<size_t>(barW)) / (vm.overviewCount - 1));
                    int halfH = (static_cast<int>(vm.overviewWave[i]) * maxHalf) / 100;
                    if (halfH < 1) halfH = 1;

                    const bool played = (wx <= playheadX);
                    uint16_t outerCol = played ? fadedCol : brightCol;
                    uint16_t innerCol = played ? fadedCore : brightCore;

                    Canvas.drawFastVLine(wx, midY - halfH, halfH * 2 + 1, outerCol);
                    int innerH = halfH / 2;
                    if (innerH >= 1) {
                        Canvas.drawFastVLine(wx, midY - innerH, innerH * 2 + 1, innerCol);
                    }
                }
            } else {
                Canvas.drawFastHLine(barX, midY, barW, brightCol);
            }

            // Crisp playhead cursor + top triangle cap
            Canvas.drawFastVLine(playheadX, waveTop - 1, (waveBot - waveTop) + 3, pal.textOnCard);
            Canvas.fillTriangle(playheadX - 2, waveTop - 2, playheadX + 2, waveTop - 2, playheadX, waveTop + 1, pal.accent2);
        }

        // 3. Bottom time row (Font0 compact monospace)
        Canvas.setFont(&fonts::Font0);
        Canvas.setTextSize(1.0);
        char curBuf[16];
        formatMs(vm.currentMs, curBuf, sizeof(curBuf));
        Canvas.setTextDatum(bottom_left);
        Canvas.setTextColor(isRec ? pal.danger : pal.textOnCard);
        Canvas.drawString(curBuf, barX, py + ph - 3);

        if (isRec) {
            Canvas.setTextDatum(bottom_center);
            Canvas.setTextColor(isPaused ? pal.primary : pal.danger);
            Canvas.drawString(isPaused ? "PAUSED" : "REC", px + pw / 2, py + ph - 3);
            Canvas.setTextDatum(bottom_right);
            Canvas.setTextColor(pal.textMuted);
            Canvas.drawString("G0:SAVE", barX + barW, py + ph - 3);
        } else {
            char totBuf[16];
            formatMs(vm.totalMs, totBuf, sizeof(totBuf));
            Canvas.setTextDatum(bottom_center);
            Canvas.setTextColor(pal.textMuted);
            Canvas.drawString(isPaused ? "PAUSED" : "</> SEEK", px + pw / 2, py + ph - 3);
            Canvas.setTextDatum(bottom_right);
            Canvas.setTextColor(pal.textOnCard);
            Canvas.drawString(totBuf, barX + barW, py + ph - 3);
        }
        Canvas.setFont(&fonts::efontCN_14);
    }

    Canvas.setTextDatum(oldDatum);
    pushCanvas();
}

}
