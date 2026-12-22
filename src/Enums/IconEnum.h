#ifndef ICON_ENUM_H
#define ICON_ENUM_H

#include <unordered_map>
#include <functional>

enum class IconEnum {
    None,
    CreateVault,
    LoadVault,
    SdCard,
    ImportCsv,
    Settings,
    AddEntry,
    SelectEntry,
    DeleteEntry,
    Keyboard,
    Recorder,
};

class IconEnumMapper {
public:
    static std::string toString(IconEnum icon) {
        static const std::unordered_map<IconEnum, std::string> iconToStringMap = {
            {IconEnum::None, "None"},
            {IconEnum::CreateVault, "Create Vault"},
            {IconEnum::LoadVault, "Load Vault"},
            {IconEnum::SdCard, "Load File"},
            {IconEnum::ImportCsv, "Import CSV"},
            {IconEnum::Settings, "Settings"},
            {IconEnum::AddEntry, "New Password"},
            {IconEnum::SelectEntry, "My Passwords"},
            {IconEnum::DeleteEntry, "Del Password"},
            {IconEnum::Keyboard, "Keyboard"},
            {IconEnum::Recorder, "Recorder"}
        };

        auto it = iconToStringMap.find(icon);
        return it != iconToStringMap.end() ? it->second : "Unknown Icon";
    }

    static std::vector<std::string> getIconNames(const std::vector<IconEnum>& icons) {
        std::vector<std::string> iconNames;
        for (const auto& icon : icons) {
            iconNames.push_back(toString(icon));
        }
        return iconNames;
    }
};

#endif // ICON_ENUM_H
