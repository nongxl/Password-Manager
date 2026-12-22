#ifndef THEME_STYLE_H
#define THEME_STYLE_H

#include <cstdint>
#include <M5Cardputer.h>
#include <Enums/ThemeEnum.h>

namespace views {

struct ThemePalette {
    uint16_t bg;
    uint16_t surface;
    uint16_t surfaceAlt;
    uint16_t primary;
    uint16_t accent2;
    uint16_t border;
    uint16_t borderSubtle;
    uint16_t textOnBg;
    uint16_t textOnCard;
    uint16_t textOnPrimary;
    uint16_t textMuted;
    uint16_t danger;
    uint16_t success;
    uint16_t shadow;
};

enum class ThemeIconKind : uint8_t {
    OpenVault = 0,
    CreateVault,
    SdCard,
    NvsVault,
    ImportCsv,
    Keyboard,
    Recorder,
    Settings,
    MyPasswords,
    NewPassword,
    DelPassword
};

enum class AudioStatusIcon : uint8_t {
    None = 0,
    Recording,
    RecPaused,
    Playing,
    PlayPaused
};

class ThemeStyle {
public:
    static const ThemePalette& getPalette(ThemeEnum theme);

    static void drawBackground(M5Canvas& canvas, ThemeEnum theme);
    static void drawChamferRect(M5Canvas& canvas, int x, int y, int w, int h, int cut,
                                uint16_t fillColor, uint16_t borderColor, bool filled);
    static void drawHazardStripes(M5Canvas& canvas, int x, int y, int w, int h,
                                  uint16_t stripeColor, uint16_t bgColor);

    static void drawPanel(M5Canvas& canvas, ThemeEnum theme, int x, int y, int w, int h,
                          bool selected = false, bool isHeroCard = false);
    static void drawListRow(M5Canvas& canvas, ThemeEnum theme, int x, int y, int w, int h,
                            bool selected);
    static void drawCursor(M5Canvas& canvas, ThemeEnum theme, int rx, int ry, int rw, int rh);

    static void drawBattery(M5Canvas& canvas, ThemeEnum theme, int x, int y, int level);
    static void drawAudioStatusIcon(M5Canvas& canvas, ThemeEnum theme, int x, int y,
                                    AudioStatusIcon status, bool blinkOn);
    static void drawMiniLock(M5Canvas& canvas, ThemeEnum theme, int x, int y, bool locked);
    static void drawIcon(M5Canvas& canvas, ThemeEnum theme, ThemeIconKind icon, int cx, int cy);
};

} // namespace views

#endif // THEME_STYLE_H
