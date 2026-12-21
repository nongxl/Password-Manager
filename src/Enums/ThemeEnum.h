#ifndef THEME_ENUM_H
#define THEME_ENUM_H

#include <cstdint>
#include <string>
#include <vector>

enum class ThemeEnum : uint8_t {
    ColdWallet = 0,
    CrtTerminal = 1,
    RetroPixel = 2,
    TacticalHud = 3
};

class ThemeEnumMapper {
public:
    static std::string toKey(ThemeEnum theme) {
        switch (theme) {
            case ThemeEnum::ColdWallet:  return "ColdWallet";
            case ThemeEnum::CrtTerminal: return "CrtTerminal";
            case ThemeEnum::RetroPixel:  return "RetroPixel";
            case ThemeEnum::TacticalHud: return "TacticalHud";
            default:                     return "ColdWallet";
        }
    }

    static ThemeEnum fromKey(const std::string& key) {
        if (key == "CrtTerminal") return ThemeEnum::CrtTerminal;
        if (key == "RetroPixel")  return ThemeEnum::RetroPixel;
        if (key == "TacticalHud") return ThemeEnum::TacticalHud;
        return ThemeEnum::ColdWallet;
    }

    static std::string toDisplayNameKey(ThemeEnum theme) {
        switch (theme) {
            case ThemeEnum::ColdWallet:  return "Cold Wallet";
            case ThemeEnum::CrtTerminal: return "CRT Terminal";
            case ThemeEnum::RetroPixel:  return "Retro Pixel";
            case ThemeEnum::TacticalHud: return "Tactical HUD";
            default:                     return "Cold Wallet";
        }
    }

    static std::vector<ThemeEnum> getAllThemes() {
        return {
            ThemeEnum::ColdWallet,
            ThemeEnum::CrtTerminal,
            ThemeEnum::RetroPixel,
            ThemeEnum::TacticalHud
        };
    }
};

#endif // THEME_ENUM_H
