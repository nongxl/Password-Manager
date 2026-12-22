#include "ThemeStyle.h"

namespace views {

namespace {

const ThemePalette kColdWallet = {
    0x1082, // bg: #121212
    0x18E3, // surface: #1E1E1E
    0x2945, // surfaceAlt: #2B2B2B
    0xFAA0, // primary: #FF5500
    0xFAA0, // accent2: #FF5500
    0x8C72, // border: #888E93
    0x39E8, // borderSubtle: #3A3D40
    0xFFFF, // textOnBg: #FFFFFF
    0xFFFF, // textOnCard: #FFFFFF
    0xFFFF, // textOnPrimary: #FFFFFF
    0x8C72, // textMuted: #888E93
    0xF9C6, // danger
    0x362B, // success
    0x0841  // shadow
};

const ThemePalette kCrtTerminal = {
    0x0000, // bg: #000000
    0x00C0, // surface: #001800
    0x0120, // surfaceAlt: #002600
    0x07E8, // primary: #00FF41
    0x0666, // accent2: #00CC33
    0x07E8, // border: #00FF41
    0x0444, // borderSubtle: #008822
    0x07E8, // textOnBg: #00FF41
    0x07E8, // textOnCard: #00FF41
    0x0000, // textOnPrimary: #000000
    0x0444, // textMuted: #008822
    0xF986, // danger
    0x07E8, // success
    0x0000  // shadow
};

const ThemePalette kRetroPixel = {
    0x194A, // bg: #1D2B53
    0xFF9D, // surface: #FFF1E8
    0xE6B8, // surfaceAlt: #E6D5C7
    0xFF64, // primary: #FFEC27
    0xF809, // accent2: #FF004D
    0x0000, // border: #000000
    0x5AA9, // borderSubtle: #5F574F
    0xFF9D, // textOnBg: #FFF1E8
    0x194A, // textOnCard: #1D2B53
    0x194A, // textOnPrimary: #1D2B53
    0x5AA9, // textMuted: #5F574F
    0xF809, // danger: #FF004D
    0x0726, // success: #00E436
    0x08A5  // shadow
};

const ThemePalette kTacticalHud = {
    0x1903, // bg: #1B201D
    0x2165, // surface: #262D29
    0x31E6, // surfaceAlt: #333C37
    0xD9C3, // primary: #D9381E
    0x073F, // accent2: #00E5FF
    0x7C4F, // border: #7E887E
    0x4AA9, // borderSubtle: #48544C
    0xDE77, // textOnBg: #D8CCB8
    0xDE77, // textOnCard: #D8CCB8
    0xFFFF, // textOnPrimary: #FFFFFF
    0x7C4F, // textMuted: #7E887E
    0xD9C3, // danger: #D9381E
    0x65CB, // success
    0x10A2  // shadow
};

void drawCornerBrackets(M5Canvas& canvas, int x, int y, int w, int h, int len, uint16_t color, int thickness = 1) {
    for (int t = 0; t < thickness; ++t) {
        // Top-left
        canvas.drawFastHLine(x + t, y + t, len, color);
        canvas.drawFastVLine(x + t, y + t, len, color);
        // Top-right
        canvas.drawFastHLine(x + w - len - t, y + t, len, color);
        canvas.drawFastVLine(x + w - 1 - t, y + t, len, color);
        // Bottom-left
        canvas.drawFastHLine(x + t, y + h - 1 - t, len, color);
        canvas.drawFastVLine(x + t, y + h - len - t, len, color);
        // Bottom-right
        canvas.drawFastHLine(x + w - len - t, y + h - 1 - t, len, color);
        canvas.drawFastVLine(x + w - 1 - t, y + h - len - t, len, color);
    }
}

void drawPixelKey(M5Canvas& canvas, int x, int y, uint16_t fill, uint16_t outline, uint16_t highlight) {
    // 16-bit style key pointing right-down
    canvas.fillRect(x, y, 10, 10, outline);
    canvas.fillRect(x + 1, y + 1, 8, 8, fill);
    canvas.fillRect(x + 3, y + 3, 4, 4, outline);
    canvas.fillRect(x + 2, y + 2, 2, 2, highlight);
    // Shaft
    canvas.fillRect(x + 10, y + 3, 14, 4, outline);
    canvas.fillRect(x + 10, y + 4, 13, 2, fill);
    // Teeth
    canvas.fillRect(x + 16, y + 7, 3, 4, outline);
    canvas.fillRect(x + 17, y + 7, 1, 3, fill);
    canvas.fillRect(x + 20, y + 7, 3, 5, outline);
    canvas.fillRect(x + 21, y + 7, 1, 4, fill);
}

void drawColdWalletIcon(M5Canvas& canvas, ThemeIconKind icon, int cx, int cy, const ThemePalette& p) {
    uint16_t fg = p.textOnCard;
    uint16_t acc = p.primary;
    uint16_t mut = p.textMuted;

    switch (icon) {
        case ThemeIconKind::OpenVault:
        case ThemeIconKind::MyPasswords: {
            // Minimalist wireframe key + padlock
            canvas.drawCircle(cx - 10, cy + 2, 6, fg);
            canvas.drawCircle(cx - 10, cy + 2, 2, acc);
            canvas.drawFastHLine(cx - 4, cy + 2, 10, fg);
            canvas.drawFastVLine(cx + 2, cy + 2, 4, fg);
            // Lock on right
            canvas.drawArc(cx + 10, cy - 4, 6, 4, 180, 360, fg);
            canvas.drawRoundRect(cx + 2, cy - 4, 16, 14, 2, fg);
            canvas.fillCircle(cx + 10, cy + 2, 2, acc);
            canvas.drawFastVLine(cx + 10, cy + 4, 3, acc);
            break;
        }
        case ThemeIconKind::CreateVault: {
            // Minimalist document with folded corner + small lock
            canvas.drawRect(cx - 12, cy - 14, 24, 28, fg);
            canvas.fillTriangle(cx + 4, cy - 14, cx + 12, cy - 14, cx + 12, cy - 6, p.surface);
            canvas.drawTriangle(cx + 4, cy - 14, cx + 4, cy - 6, cx + 12, cy - 6, acc);
            canvas.drawFastHLine(cx - 7, cy - 2, 12, mut);
            canvas.drawFastHLine(cx - 7, cy + 3, 14, mut);
            canvas.drawFastHLine(cx - 7, cy + 8, 9, acc);
            break;
        }
        case ThemeIconKind::SdCard: {
            // Geometric SD card outline with orange contacts
            canvas.drawLine(cx - 11, cy - 14, cx + 6, cy - 14, fg);
            canvas.drawLine(cx + 6, cy - 14, cx + 11, cy - 8, fg);
            canvas.drawLine(cx + 11, cy - 8, cx + 11, cy + 14, fg);
            canvas.drawLine(cx + 11, cy + 14, cx - 11, cy + 14, fg);
            canvas.drawLine(cx - 11, cy + 14, cx - 11, cy - 14, fg);
            canvas.drawRect(cx - 7, cy - 4, 14, 12, mut);
            for (int i = 0; i < 4; ++i) {
                canvas.fillRect(cx - 8 + i * 5, cy - 12, 3, 5, acc);
            }
            break;
        }
        case ThemeIconKind::NvsVault: {
            // Minimalist IC chip
            canvas.drawRoundRect(cx - 10, cy - 10, 20, 20, 2, fg);
            canvas.drawRect(cx - 5, cy - 5, 10, 10, acc);
            for (int i = -6; i <= 6; i += 6) {
                canvas.drawFastVLine(cx + i, cy - 14, 4, mut);
                canvas.drawFastVLine(cx + i, cy + 10, 4, mut);
                canvas.drawFastHLine(cx - 14, cy + i, 4, mut);
                canvas.drawFastHLine(cx + 10, cy + i, 4, mut);
            }
            break;
        }
        case ThemeIconKind::ImportCsv: {
            // Minimalist table + downward arrow
            canvas.drawRoundRect(cx - 13, cy - 13, 26, 20, 2, fg);
            canvas.drawFastHLine(cx - 13, cy - 6, 26, mut);
            canvas.drawFastVLine(cx - 4, cy - 6, 13, mut);
            canvas.drawFastVLine(cx + 5, cy - 6, 13, mut);
            canvas.drawFastVLine(cx, cy + 2, 11, acc);
            canvas.drawLine(cx - 4, cy + 9, cx, cy + 13, acc);
            canvas.drawLine(cx + 4, cy + 9, cx, cy + 13, acc);
            break;
        }
        case ThemeIconKind::Keyboard: {
            // Precision hardware keyboard outline
            canvas.drawRoundRect(cx - 18, cy - 10, 36, 20, 2, fg);
            for (int r = 0; r < 2; ++r) {
                for (int c = 0; c < 5; ++c) {
                    canvas.drawRect(cx - 14 + c * 6, cy - 6 + r * 6, 4, 4, mut);
                }
            }
            canvas.fillRect(cx - 10, cy + 5, 20, 3, acc);
            break;
        }
        case ThemeIconKind::Recorder: {
            // Minimalist condenser mic capsule + stand + red REC dot
            canvas.drawRoundRect(cx - 6, cy - 13, 12, 18, 6, fg);
            canvas.drawFastHLine(cx - 3, cy - 8, 6, mut);
            canvas.drawFastHLine(cx - 3, cy - 4, 6, mut);
            canvas.drawFastHLine(cx - 3, cy, 6, mut);
            // U-shaped cradle
            canvas.drawArc(cx, cy, 10, 9, 0, 180, fg);
            canvas.drawFastVLine(cx - 10, cy - 4, 5, fg);
            canvas.drawFastVLine(cx + 9, cy - 4, 5, fg);
            // Stand & base
            canvas.drawFastVLine(cx, cy + 9, 5, fg);
            canvas.drawFastHLine(cx - 7, cy + 14, 15, fg);
            // REC indicator dot
            canvas.fillCircle(cx + 12, cy - 10, 3, p.danger);
            break;
        }
        case ThemeIconKind::Settings: {
            // Precision wireframe gear
            for (int i = 0; i < 8; ++i) {
                int a = i * 45;
                canvas.fillArc(cx, cy, 14, 11, a - 10, a + 10, fg);
            }
            canvas.drawCircle(cx, cy, 11, fg);
            canvas.drawCircle(cx, cy, 5, acc);
            break;
        }
        case ThemeIconKind::NewPassword: {
            canvas.drawCircle(cx, cy, 14, mut);
            canvas.fillRect(cx - 9, cy - 1, 18, 3, acc);
            canvas.fillRect(cx - 1, cy - 9, 3, 18, acc);
            break;
        }
        case ThemeIconKind::DelPassword: {
            canvas.drawRoundRect(cx - 10, cy - 9, 20, 22, 2, fg);
            canvas.drawFastHLine(cx - 13, cy - 12, 26, acc);
            canvas.drawRect(cx - 4, cy - 15, 8, 3, acc);
            canvas.drawFastVLine(cx - 4, cy - 4, 12, mut);
            canvas.drawFastVLine(cx, cy - 4, 12, mut);
            canvas.drawFastVLine(cx + 4, cy - 4, 12, mut);
            break;
        }
    }
}

void drawCrtIcon(M5Canvas& canvas, ThemeIconKind icon, int cx, int cy, const ThemePalette& p) {
    uint16_t hi = p.primary;
    uint16_t lo = p.borderSubtle;
    uint16_t dim = p.surfaceAlt;

    switch (icon) {
        case ThemeIconKind::OpenVault:
        case ThemeIconKind::MyPasswords: {
            // 1-bit pixel key + lock
            canvas.drawRect(cx - 15, cy - 4, 10, 10, hi);
            canvas.fillRect(cx - 12, cy - 1, 4, 4, dim);
            canvas.fillRect(cx - 5, cy, 12, 2, hi);
            canvas.fillRect(cx + 1, cy + 2, 2, 3, hi);
            canvas.fillRect(cx + 4, cy + 2, 2, 4, hi);
            // Lock on right
            canvas.drawRect(cx + 6, cy - 12, 10, 8, lo);
            canvas.fillRect(cx + 4, cy - 4, 14, 12, hi);
            canvas.fillRect(cx + 6, cy - 2, 10, 8, dim);
            canvas.fillRect(cx + 10, cy, 2, 4, hi);
            break;
        }
        case ThemeIconKind::CreateVault: {
            canvas.fillRect(cx - 12, cy - 14, 24, 28, dim);
            canvas.drawRect(cx - 12, cy - 14, 24, 28, hi);
            canvas.fillRect(cx - 8, cy - 9, 12, 2, hi);
            canvas.fillRect(cx - 8, cy - 4, 16, 2, lo);
            canvas.fillRect(cx - 8, cy + 1, 16, 2, lo);
            canvas.fillRect(cx + 2, cy + 6, 6, 2, hi);
            canvas.fillRect(cx + 4, cy + 4, 2, 6, hi);
            break;
        }
        case ThemeIconKind::SdCard: {
            canvas.fillRect(cx - 11, cy - 14, 22, 28, dim);
            canvas.drawRect(cx - 11, cy - 14, 22, 28, hi);
            for (int i = 0; i < 4; ++i) {
                canvas.fillRect(cx - 8 + i * 5, cy - 11, 3, 5, hi);
            }
            canvas.drawRect(cx - 7, cy - 2, 14, 12, lo);
            canvas.fillRect(cx - 4, cy + 2, 8, 2, hi);
            break;
        }
        case ThemeIconKind::NvsVault: {
            canvas.fillRect(cx - 10, cy - 10, 20, 20, dim);
            canvas.drawRect(cx - 10, cy - 10, 20, 20, hi);
            canvas.fillRect(cx - 4, cy - 4, 8, 8, hi);
            for (int i = -6; i <= 6; i += 6) {
                canvas.fillRect(cx + i - 1, cy - 14, 2, 4, lo);
                canvas.fillRect(cx + i - 1, cy + 10, 2, 4, lo);
                canvas.fillRect(cx - 14, cy + i - 1, 4, 2, lo);
                canvas.fillRect(cx + 10, cy + i - 1, 4, 2, lo);
            }
            break;
        }
        case ThemeIconKind::ImportCsv: {
            canvas.drawRect(cx - 14, cy - 13, 28, 18, hi);
            canvas.fillRect(cx - 12, cy - 11, 24, 14, dim);
            canvas.drawFastHLine(cx - 12, cy - 5, 24, lo);
            canvas.fillRect(cx - 1, cy + 2, 2, 10, hi);
            canvas.fillRect(cx - 5, cy + 8, 10, 2, hi);
            canvas.fillRect(cx - 3, cy + 10, 6, 2, hi);
            break;
        }
        case ThemeIconKind::Keyboard: {
            canvas.fillRect(cx - 18, cy - 10, 36, 20, dim);
            canvas.drawRect(cx - 18, cy - 10, 36, 20, hi);
            for (int r = 0; r < 2; ++r) {
                for (int c = 0; c < 6; ++c) {
                    canvas.fillRect(cx - 15 + c * 5, cy - 6 + r * 5, 3, 3, lo);
                }
            }
            canvas.fillRect(cx - 10, cy + 5, 20, 3, hi);
            break;
        }
        case ThemeIconKind::Recorder: {
            // Phosphor wireframe mic + symmetric soundwave arcs
            canvas.fillRect(cx - 5, cy - 12, 10, 16, dim);
            canvas.drawRect(cx - 5, cy - 12, 10, 16, hi);
            canvas.drawFastHLine(cx - 3, cy - 8, 6, lo);
            canvas.drawFastHLine(cx - 3, cy - 4, 6, lo);
            canvas.drawFastHLine(cx - 3, cy, 6, lo);
            // Stand
            canvas.drawFastHLine(cx - 8, cy + 7, 16, hi);
            canvas.drawFastVLine(cx - 8, cy - 2, 10, hi);
            canvas.drawFastVLine(cx + 8, cy - 2, 10, hi);
            canvas.drawFastVLine(cx, cy + 7, 6, hi);
            canvas.drawFastHLine(cx - 6, cy + 13, 13, hi);
            // Side soundwaves
            canvas.drawFastVLine(cx - 12, cy - 7, 6, lo);
            canvas.drawFastVLine(cx - 15, cy - 10, 12, lo);
            canvas.drawFastVLine(cx + 12, cy - 7, 6, lo);
            canvas.drawFastVLine(cx + 15, cy - 10, 12, lo);
            break;
        }
        case ThemeIconKind::Settings: {
            canvas.fillRect(cx - 12, cy - 12, 24, 24, dim);
            for (int i = -1; i <= 1; ++i) {
                canvas.fillRect(cx - 3, cy - 15, 6, 30, hi);
                canvas.fillRect(cx - 15, cy - 3, 30, 6, hi);
            }
            canvas.drawRect(cx - 10, cy - 10, 20, 20, hi);
            canvas.fillRect(cx - 6, cy - 6, 12, 12, dim);
            canvas.drawRect(cx - 4, cy - 4, 8, 8, hi);
            break;
        }
        case ThemeIconKind::NewPassword: {
            canvas.drawRect(cx - 14, cy - 14, 28, 28, lo);
            canvas.fillRect(cx - 9, cy - 2, 18, 4, hi);
            canvas.fillRect(cx - 2, cy - 9, 4, 18, hi);
            break;
        }
        case ThemeIconKind::DelPassword: {
            canvas.drawRect(cx - 14, cy - 14, 28, 28, lo);
            canvas.fillRect(cx - 9, cy - 2, 18, 4, hi);
            break;
        }
    }
}

void drawRetroPixelIcon(M5Canvas& canvas, ThemeIconKind icon, int cx, int cy, const ThemePalette& p) {
    const uint16_t blk = 0x0000;
    const uint16_t gold = 0xFF64;     // #FFEC27
    const uint16_t amber = 0xFD20;    // #FFA300
    const uint16_t wood = 0xAB46;     // #AB5236
    const uint16_t woodDark = 0x51C3; // #542818
    const uint16_t red = 0xF809;      // #FF004D
    const uint16_t green = 0x0726;    // #00E436
    const uint16_t blue = 0x2D7F;     // #29ADFF
    const uint16_t navy = 0x194A;     // #1D2B53
    const uint16_t cream = 0xFF9D;    // #FFF1E8
    const uint16_t grey = 0xC618;     // #C2C3C7

    switch (icon) {
        case ThemeIconKind::OpenVault: {
            // 16-bit treasure chest
            canvas.fillRect(cx - 16, cy - 13, 32, 26, blk);
            canvas.fillRect(cx - 14, cy - 11, 28, 10, wood);
            canvas.fillRect(cx - 14, cy + 1, 28, 10, woodDark);
            // Gold trim bands
            canvas.fillRect(cx - 14, cy - 11, 3, 22, gold);
            canvas.fillRect(cx + 11, cy - 11, 3, 22, gold);
            canvas.fillRect(cx - 14, cy - 1, 28, 3, gold);
            // Center lockplate
            canvas.fillRect(cx - 4, cy - 3, 8, 8, blk);
            canvas.fillRect(cx - 3, cy - 2, 6, 6, gold);
            canvas.fillRect(cx - 1, cy, 2, 3, blk);
            break;
        }
        case ThemeIconKind::CreateVault: {
            // Pixel scroll/blueprint + gold star
            canvas.fillRect(cx - 12, cy - 14, 24, 28, blk);
            canvas.fillRect(cx - 10, cy - 12, 20, 24, cream);
            canvas.fillRect(cx + 4, cy - 12, 6, 6, gold);
            canvas.fillRect(cx - 7, cy - 6, 10, 2, blue);
            canvas.fillRect(cx - 7, cy - 1, 14, 2, navy);
            canvas.fillRect(cx - 7, cy + 4, 10, 2, navy);
            canvas.fillRect(cx + 2, cy + 3, 6, 6, green);
            break;
        }
        case ThemeIconKind::SdCard: {
            // Retro floppy / SD cartridge
            canvas.fillRect(cx - 13, cy - 14, 26, 28, blk);
            canvas.fillRect(cx - 11, cy - 12, 22, 24, blue);
            canvas.fillRect(cx - 7, cy - 12, 14, 8, grey);
            canvas.fillRect(cx - 3, cy - 10, 3, 4, navy);
            canvas.fillRect(cx - 8, cy + 1, 16, 11, cream);
            canvas.fillRect(cx - 5, cy + 4, 10, 2, red);
            canvas.fillRect(cx - 5, cy + 8, 8, 2, navy);
            break;
        }
        case ThemeIconKind::NvsVault: {
            // Pixel cartridge chip
            for (int i = -6; i <= 6; i += 6) {
                canvas.fillRect(cx + i - 1, cy - 15, 3, 30, gold);
                canvas.fillRect(cx - 15, cy + i - 1, 30, 3, gold);
            }
            canvas.fillRect(cx - 11, cy - 11, 22, 22, blk);
            canvas.fillRect(cx - 9, cy - 9, 18, 18, navy);
            canvas.fillRect(cx - 5, cy - 5, 10, 10, red);
            canvas.fillRect(cx - 3, cy - 3, 4, 4, gold);
            break;
        }
        case ThemeIconKind::ImportCsv: {
            // Pixel disk + green arrow
            canvas.fillRect(cx - 14, cy - 14, 28, 18, blk);
            canvas.fillRect(cx - 12, cy - 12, 24, 14, cream);
            canvas.fillRect(cx - 12, cy - 12, 24, 5, blue);
            canvas.fillRect(cx - 3, cy + 2, 6, 8, blk);
            canvas.fillRect(cx - 1, cy + 3, 2, 6, green);
            canvas.fillRect(cx - 6, cy + 8, 12, 4, green);
            break;
        }
        case ThemeIconKind::Keyboard: {
            // Cute pixel gamepad/keyboard
            canvas.fillRect(cx - 18, cy - 10, 36, 20, blk);
            canvas.fillRect(cx - 16, cy - 8, 32, 16, grey);
            for (int c = 0; c < 5; ++c) {
                canvas.fillRect(cx - 13 + c * 6, cy - 5, 4, 4, navy);
            }
            canvas.fillRect(cx - 13, cy + 2, 4, 4, red);
            canvas.fillRect(cx - 7, cy + 2, 14, 4, gold);
            canvas.fillRect(cx + 9, cy + 2, 4, 4, green);
            break;
        }
        case ThemeIconKind::Recorder: {
            // Retro pixel tape / cassette recorder with red REC lamp
            canvas.fillRect(cx - 15, cy - 10, 32, 22, blk);
            canvas.fillRect(cx - 14, cy - 11, 30, 22, blk);
            canvas.fillRect(cx - 12, cy - 9, 26, 18, gold);
            canvas.fillRect(cx - 10, cy - 7, 22, 10, navy);
            // Tape reels
            canvas.fillRect(cx - 8, cy - 5, 6, 6, cream);
            canvas.fillRect(cx - 6, cy - 3, 2, 2, blk);
            canvas.fillRect(cx + 4, cy - 5, 6, 6, cream);
            canvas.fillRect(cx + 6, cy - 3, 2, 2, blk);
            // Bottom label bar + REC dot
            canvas.fillRect(cx - 8, cy + 5, 12, 3, amber);
            canvas.fillRect(cx + 7, cy + 4, 4, 4, red);
            break;
        }
        case ThemeIconKind::Settings: {
            // Pixel gear
            canvas.fillRect(cx - 4, cy - 15, 8, 30, blk);
            canvas.fillRect(cx - 15, cy - 4, 30, 8, blk);
            canvas.fillRect(cx - 11, cy - 11, 22, 22, blk);
            canvas.fillRect(cx - 2, cy - 13, 4, 26, grey);
            canvas.fillRect(cx - 13, cy - 2, 26, 4, grey);
            canvas.fillRect(cx - 9, cy - 9, 18, 18, grey);
            canvas.fillRect(cx - 5, cy - 5, 10, 10, blk);
            canvas.fillRect(cx - 3, cy - 3, 6, 6, gold);
            break;
        }
        case ThemeIconKind::MyPasswords: {
            // Gold pixel key
            drawPixelKey(canvas, cx - 12, cy - 5, gold, blk, cream);
            break;
        }
        case ThemeIconKind::NewPassword: {
            // Green pixel plus badge
            canvas.fillRect(cx - 12, cy - 12, 24, 24, blk);
            canvas.fillRect(cx - 10, cy - 10, 20, 20, green);
            canvas.fillRect(cx - 7, cy - 2, 14, 4, cream);
            canvas.fillRect(cx - 2, cy - 7, 4, 14, cream);
            break;
        }
        case ThemeIconKind::DelPassword: {
            // Red pixel minus/cross badge
            canvas.fillRect(cx - 12, cy - 12, 24, 24, blk);
            canvas.fillRect(cx - 10, cy - 10, 20, 20, red);
            canvas.fillRect(cx - 7, cy - 2, 14, 4, cream);
            break;
        }
    }
}

void drawTacticalIcon(M5Canvas& canvas, ThemeIconKind icon, int cx, int cy, const ThemePalette& p) {
    uint16_t fg = p.textOnCard;
    uint16_t red = p.primary;
    uint16_t cyan = p.accent2;
    uint16_t mut = p.border;

    switch (icon) {
        case ThemeIconKind::OpenVault:
        case ThemeIconKind::MyPasswords: {
            // Tactical shield + keyhole
            ThemeStyle::drawChamferRect(canvas, cx - 13, cy - 14, 26, 28, 5, p.surfaceAlt, fg, true);
            canvas.fillCircle(cx, cy - 2, 5, red);
            canvas.fillTriangle(cx - 3, cy + 1, cx + 3, cy + 1, cx, cy + 9, red);
            canvas.fillCircle(cx, cy - 2, 2, p.surface);
            break;
        }
        case ThemeIconKind::CreateVault: {
            ThemeStyle::drawChamferRect(canvas, cx - 12, cy - 14, 24, 28, 4, p.surfaceAlt, fg, true);
            canvas.fillRect(cx - 7, cy - 7, 14, 2, cyan);
            canvas.fillRect(cx - 7, cy - 2, 14, 2, mut);
            canvas.fillRect(cx - 7, cy + 3, 9, 2, mut);
            canvas.fillRect(cx + 3, cy + 4, 6, 2, red);
            canvas.fillRect(cx + 5, cy + 2, 2, 6, red);
            break;
        }
        case ThemeIconKind::SdCard: {
            ThemeStyle::drawChamferRect(canvas, cx - 11, cy - 14, 22, 28, 5, p.surfaceAlt, fg, true);
            for (int i = 0; i < 4; ++i) {
                canvas.fillRect(cx - 7 + i * 4, cy - 11, 2, 5, cyan);
            }
            canvas.drawRect(cx - 7, cy - 2, 14, 11, mut);
            canvas.fillRect(cx - 4, cy + 2, 8, 3, red);
            break;
        }
        case ThemeIconKind::NvsVault: {
            ThemeStyle::drawChamferRect(canvas, cx - 11, cy - 11, 22, 22, 4, p.surfaceAlt, fg, true);
            canvas.fillRect(cx - 5, cy - 5, 10, 10, red);
            for (int i = -6; i <= 6; i += 6) {
                canvas.fillRect(cx + i - 1, cy - 15, 2, 4, cyan);
                canvas.fillRect(cx + i - 1, cy + 11, 2, 4, cyan);
                canvas.fillRect(cx - 15, cy + i - 1, 4, 2, cyan);
                canvas.fillRect(cx + 11, cy + i - 1, 4, 2, cyan);
            }
            break;
        }
        case ThemeIconKind::ImportCsv: {
            ThemeStyle::drawChamferRect(canvas, cx - 14, cy - 13, 28, 18, 3, p.surfaceAlt, fg, true);
            canvas.drawFastHLine(cx - 10, cy - 6, 20, mut);
            canvas.fillRect(cx - 2, cy + 2, 4, 8, cyan);
            canvas.fillTriangle(cx - 6, cy + 8, cx + 6, cy + 8, cx, cy + 14, cyan);
            break;
        }
        case ThemeIconKind::Keyboard: {
            ThemeStyle::drawChamferRect(canvas, cx - 18, cy - 10, 36, 20, 4, p.surfaceAlt, fg, true);
            for (int r = 0; r < 2; ++r) {
                for (int c = 0; c < 5; ++c) {
                    canvas.fillRect(cx - 14 + c * 6, cy - 6 + r * 5, 4, 3, mut);
                }
            }
            canvas.fillRect(cx - 10, cy + 5, 20, 3, red);
            break;
        }
        case ThemeIconKind::Recorder: {
            // Tactical chamfered audio module + pickup core + REC light + cyan ticks
            ThemeStyle::drawChamferRect(canvas, cx - 13, cy - 13, 26, 26, 5, p.surfaceAlt, fg, true);
            canvas.fillRoundRect(cx - 4, cy - 8, 8, 12, 4, fg);
            canvas.fillRect(cx - 2, cy - 5, 4, 2, cyan);
            canvas.fillRect(cx - 2, cy - 1, 4, 2, cyan);
            canvas.drawFastHLine(cx - 7, cy + 6, 14, mut);
            canvas.drawFastVLine(cx, cy + 6, 4, mut);
            // Cyan audio ticks
            canvas.fillRect(cx - 10, cy - 4, 2, 8, cyan);
            canvas.fillRect(cx + 8, cy - 4, 2, 8, cyan);
            // Red REC LED
            canvas.fillCircle(cx + 8, cy - 8, 2, red);
            break;
        }
        case ThemeIconKind::Settings: {
            // Tactical reticle gear
            canvas.drawCircle(cx, cy, 13, fg);
            canvas.drawCircle(cx, cy, 8, mut);
            canvas.fillCircle(cx, cy, 4, red);
            canvas.drawFastVLine(cx, cy - 16, 6, cyan);
            canvas.drawFastVLine(cx, cy + 11, 6, cyan);
            canvas.drawFastHLine(cx - 16, cy, 6, cyan);
            canvas.drawFastHLine(cx + 11, cy, 6, cyan);
            break;
        }
        case ThemeIconKind::NewPassword: {
            ThemeStyle::drawChamferRect(canvas, cx - 13, cy - 13, 26, 26, 5, p.surfaceAlt, fg, true);
            canvas.fillRect(cx - 8, cy - 2, 16, 4, cyan);
            canvas.fillRect(cx - 2, cy - 8, 4, 16, cyan);
            break;
        }
        case ThemeIconKind::DelPassword: {
            ThemeStyle::drawChamferRect(canvas, cx - 13, cy - 13, 26, 26, 5, p.surfaceAlt, fg, true);
            canvas.fillRect(cx - 8, cy - 2, 16, 4, red);
            break;
        }
    }
}

} // namespace

const ThemePalette& ThemeStyle::getPalette(ThemeEnum theme) {
    switch (theme) {
        case ThemeEnum::CrtTerminal: return kCrtTerminal;
        case ThemeEnum::RetroPixel:  return kRetroPixel;
        case ThemeEnum::TacticalHud: return kTacticalHud;
        case ThemeEnum::ColdWallet:
        default:                     return kColdWallet;
    }
}

void ThemeStyle::drawBackground(M5Canvas& canvas, ThemeEnum theme) {
    const auto& p = getPalette(theme);
    canvas.fillScreen(p.bg);

    if (theme == ThemeEnum::CrtTerminal) {
        // Subtle phosphor scanlines every 2px
        for (int y = 1; y < canvas.height(); y += 2) {
            canvas.drawFastHLine(0, y, canvas.width(), 0x0080);
        }
    } else if (theme == ThemeEnum::TacticalHud) {
        // Subtle tactical HUD grid ticks
        for (int x = 20; x < canvas.width(); x += 40) {
            for (int y = 32; y < canvas.height(); y += 32) {
                canvas.drawPixel(x, y, p.borderSubtle);
            }
        }
    }
}

void ThemeStyle::drawChamferRect(M5Canvas& canvas, int x, int y, int w, int h, int cut,
                                 uint16_t fillColor, uint16_t borderColor, bool filled) {
    if (w <= 2 || h <= 2) return;
    if (cut * 2 >= w) cut = w / 3;
    if (cut * 2 >= h) cut = h / 3;

    if (filled) {
        canvas.fillRect(x + cut, y, w - 2 * cut, h, fillColor);
        canvas.fillRect(x, y + cut, w, h - 2 * cut, fillColor);
        canvas.fillTriangle(x, y + cut, x + cut, y, x + cut, y + cut, fillColor);
        canvas.fillTriangle(x + w - cut - 1, y, x + w - 1, y + cut, x + w - cut - 1, y + cut, fillColor);
        canvas.fillTriangle(x, y + h - cut - 1, x + cut, y + h - 1, x + cut, y + h - cut - 1, fillColor);
        canvas.fillTriangle(x + w - cut - 1, y + h - 1, x + w - 1, y + h - cut - 1, x + w - cut - 1, y + h - cut - 1, fillColor);
    }

    canvas.drawFastHLine(x + cut, y, w - 2 * cut, borderColor);
    canvas.drawFastHLine(x + cut, y + h - 1, w - 2 * cut, borderColor);
    canvas.drawFastVLine(x, y + cut, h - 2 * cut, borderColor);
    canvas.drawFastVLine(x + w - 1, y + cut, h - 2 * cut, borderColor);

    canvas.drawLine(x, y + cut, x + cut, y, borderColor);
    canvas.drawLine(x + w - cut - 1, y, x + w - 1, y + cut, borderColor);
    canvas.drawLine(x, y + h - cut - 1, x + cut, y + h - 1, borderColor);
    canvas.drawLine(x + w - cut - 1, y + h - 1, x + w - 1, y + h - cut - 1, borderColor);
}

void ThemeStyle::drawHazardStripes(M5Canvas& canvas, int x, int y, int w, int h,
                                   uint16_t stripeColor, uint16_t bgColor) {
    canvas.fillRect(x, y, w, h, bgColor);
    for (int i = -h; i < w; i += 6) {
        for (int row = 0; row < h; ++row) {
            int sx = x + i + row;
            for (int k = 0; k < 3; ++k) {
                int px = sx + k;
                if (px >= x && px < x + w) {
                    canvas.drawPixel(px, y + row, stripeColor);
                }
            }
        }
    }
}

void ThemeStyle::drawPanel(M5Canvas& canvas, ThemeEnum theme, int x, int y, int w, int h,
                           bool selected, bool isHeroCard) {
    const auto& p = getPalette(theme);
    uint16_t fill = selected ? p.surfaceAlt : p.surface;
    uint16_t border = selected ? p.primary : p.borderSubtle;

    switch (theme) {
        case ThemeEnum::ColdWallet: {
            canvas.fillRoundRect(x, y, w, h, 4, fill);
            canvas.drawRoundRect(x, y, w, h, 4, border);
            if (isHeroCard) {
                canvas.fillRect(x + 4, y + 1, w - 8, 3, p.primary);
            }
            break;
        }
        case ThemeEnum::CrtTerminal: {
            canvas.fillRect(x, y, w, h, fill);
            canvas.drawRect(x, y, w, h, selected ? p.borderSubtle : 0x0220);
            drawCornerBrackets(canvas, x, y, w, h, isHeroCard ? 8 : 5, selected ? p.primary : p.borderSubtle, isHeroCard ? 2 : 1);
            break;
        }
        case ThemeEnum::RetroPixel: {
            // 3D drop shadow
            canvas.fillRect(x + 2, y + 2, w, h, p.border);
            canvas.fillRect(x, y, w, h, selected ? p.surface : p.surfaceAlt);
            canvas.drawRect(x, y, w, h, p.border);
            canvas.drawRect(x + 1, y + 1, w - 2, h - 2, selected ? p.primary : p.borderSubtle);
            break;
        }
        case ThemeEnum::TacticalHud: {
            int cut = isHeroCard ? 7 : 4;
            drawChamferRect(canvas, x, y, w, h, cut, fill, selected ? p.border : p.borderSubtle, true);
            if (isHeroCard) {
                drawHazardStripes(canvas, x + w - 34, y + 3, 24, 5, p.primary, p.surface);
                // Cyan micro-ticks at bottom corners
                canvas.drawFastHLine(x + cut + 2, y + h - 3, 8, p.accent2);
                canvas.drawFastHLine(x + w - cut - 10, y + h - 3, 8, p.accent2);
            }
            break;
        }
    }
}

void ThemeStyle::drawListRow(M5Canvas& canvas, ThemeEnum theme, int x, int y, int w, int h,
                             bool selected) {
    const auto& p = getPalette(theme);
    switch (theme) {
        case ThemeEnum::ColdWallet: {
            uint16_t fill = selected ? p.primary : p.surface;
            uint16_t border = selected ? p.primary : p.borderSubtle;
            canvas.fillRoundRect(x, y, w, h, 3, fill);
            canvas.drawRoundRect(x, y, w, h, 3, border);
            break;
        }
        case ThemeEnum::CrtTerminal: {
            if (selected) {
                canvas.fillRect(x, y, w, h, p.primary);
            } else {
                canvas.fillRect(x, y, w, h, p.surface);
                canvas.drawRect(x, y, w, h, p.borderSubtle);
            }
            break;
        }
        case ThemeEnum::RetroPixel: {
            canvas.fillRect(x + 1, y + 1, w, h, p.border);
            canvas.fillRect(x, y, w, h, selected ? p.primary : p.surface);
            canvas.drawRect(x, y, w, h, p.border);
            break;
        }
        case ThemeEnum::TacticalHud: {
            uint16_t fill = selected ? p.primary : p.surface;
            uint16_t border = selected ? p.accent2 : p.borderSubtle;
            drawChamferRect(canvas, x, y, w, h, 3, fill, border, true);
            break;
        }
    }
}

void ThemeStyle::drawCursor(M5Canvas& canvas, ThemeEnum theme, int rx, int ry, int rw, int rh) {
    const auto& p = getPalette(theme);
    if (rw < 2 || rh < 2) return;

    switch (theme) {
        case ThemeEnum::ColdWallet: {
            int rad = 4;
            if (rad > rw / 2) rad = rw / 2;
            if (rad > rh / 2) rad = rh / 2;
            canvas.drawRoundRect(rx, ry, rw, rh, rad, p.primary);
            if (rw > 4 && rh > 4) {
                canvas.drawRoundRect(rx + 1, ry + 1, rw - 2, rh - 2, rad > 0 ? rad - 1 : 0, p.primary);
            }
            break;
        }
        case ThemeEnum::CrtTerminal: {
            drawCornerBrackets(canvas, rx, ry, rw, rh, 7, p.primary, 2);
            break;
        }
        case ThemeEnum::RetroPixel: {
            canvas.drawRect(rx, ry, rw, rh, p.border);
            if (rw > 4 && rh > 4) {
                canvas.drawRect(rx + 1, ry + 1, rw - 2, rh - 2, p.primary);
            }
            break;
        }
        case ThemeEnum::TacticalHud: {
            drawChamferRect(canvas, rx, ry, rw, rh, 4, p.surface, p.accent2, false);
            if (rw > 6 && rh > 6) {
                drawChamferRect(canvas, rx + 1, ry + 1, rw - 2, rh - 2, 3, p.surface, p.primary, false);
            }
            break;
        }
    }
}

void ThemeStyle::drawBattery(M5Canvas& canvas, ThemeEnum theme, int x, int y, int level) {
    const auto& p = getPalette(theme);
    uint16_t color = p.success;
    if (level < 20) color = p.danger;
    else if (level < 50) color = (theme == ThemeEnum::CrtTerminal) ? p.borderSubtle : 0xFDE0;

    int bw = 24;
    int bh = 11;

    if (theme == ThemeEnum::RetroPixel) {
        canvas.fillRect(x - 1, y - 1, bw + 2, bh + 2, p.border);
        canvas.fillRect(x, y, bw, bh, p.surface);
        canvas.fillRect(x + bw + 1, y + 3, 2, bh - 6, p.border);
        int fillW = (bw - 4) * level / 100;
        if (fillW > 0) canvas.fillRect(x + 2, y + 2, fillW, bh - 4, color);
        return;
    }

    canvas.drawRoundRect(x, y, bw, bh, (theme == ThemeEnum::CrtTerminal || theme == ThemeEnum::TacticalHud) ? 0 : 2, color);
    canvas.fillRect(x + bw, y + 3, 2, bh - 6, color);

    canvas.setTextColor(color);
    canvas.setFont(&fonts::Font0);
    canvas.setTextSize(1.0);
    char valStr[8];
    snprintf(valStr, sizeof(valStr), "%d", level);
    int tw = canvas.textWidth(valStr);
    auto oldDatum = canvas.getTextDatum();
    canvas.setTextDatum(middle_center);
    canvas.drawString(valStr, x + bw / 2, y + bh / 2 + 1);
    canvas.setTextDatum(oldDatum);
    canvas.setFont(&fonts::efontCN_14);
}

void ThemeStyle::drawAudioStatusIcon(M5Canvas& canvas, ThemeEnum theme, int x, int y,
                                      AudioStatusIcon status, bool blinkOn) {
    if (status == AudioStatusIcon::None) return;
    const auto& p = getPalette(theme);
    int cy = y + 5;
    switch (status) {
        case AudioStatusIcon::Recording:
            if (blinkOn) {
                canvas.fillCircle(x + 5, cy, 4, p.danger);
            } else {
                canvas.drawCircle(x + 5, cy, 4, p.danger);
            }
            break;
        case AudioStatusIcon::RecPaused:
            canvas.fillCircle(x + 2, cy, 2, p.danger);
            canvas.fillRect(x + 6, cy - 4, 2, 8, p.primary);
            canvas.fillRect(x + 9, cy - 4, 2, 8, p.primary);
            break;
        case AudioStatusIcon::Playing:
            canvas.fillTriangle(x + 2, cy - 4, x + 2, cy + 4, x + 10, cy, p.success);
            break;
        case AudioStatusIcon::PlayPaused:
            canvas.fillRect(x + 2, cy - 4, 3, 8, p.primary);
            canvas.fillRect(x + 7, cy - 4, 3, 8, p.primary);
            break;
        case AudioStatusIcon::None:
        default:
            break;
    }
}

void ThemeStyle::drawMiniLock(M5Canvas& canvas, ThemeEnum theme, int x, int y, bool locked) {
    const auto& p = getPalette(theme);
    uint16_t color = locked ? p.primary : p.textMuted;
    // Shackle
    canvas.drawArc(x + 4, y + 3, 3, 2, 180, 360, color);
    // Body
    canvas.fillRect(x + 1, y + 3, 7, 6, color);
    canvas.drawPixel(x + 4, y + 5, p.bg);
}

void ThemeStyle::drawIcon(M5Canvas& canvas, ThemeEnum theme, ThemeIconKind icon, int cx, int cy) {
    const auto& p = getPalette(theme);
    switch (theme) {
        case ThemeEnum::ColdWallet:
            drawColdWalletIcon(canvas, icon, cx, cy, p);
            break;
        case ThemeEnum::CrtTerminal:
            drawCrtIcon(canvas, icon, cx, cy, p);
            break;
        case ThemeEnum::RetroPixel:
            drawRetroPixelIcon(canvas, icon, cx, cy, p);
            break;
        case ThemeEnum::TacticalHud:
            drawTacticalIcon(canvas, icon, cx, cy, p);
            break;
    }
}

} // namespace views
