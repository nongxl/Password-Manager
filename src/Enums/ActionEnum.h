#ifndef ACTION_ENUM_H
#define ACTION_ENUM_H
#include <unordered_map>
#include <vector>
#include <string>
#include <Services/I18nService.h>

enum class ActionEnum {
    None = -1,

    // File-related actions
    OpenVault,
    CreateVault,
    ImportCsv,
    CloseVault,
    LoadSdVault,
    LoadNvsVault,
    ExportToSd,

    // Entry-related actions
    SelectEntry,
    CreateEntry,
    DeleteEntry,

    // Field-related actions
    SelectField,
    UpdateField,

    // App-level actions
    SendToUsb,
    ShowHelp,
    UpdateSettings,
    UsbKeyboard,
    Recorder
};

class ActionEnumMapper {
public:
    static std::string toString(ActionEnum action) {
        static const std::unordered_map<ActionEnum, std::string> actionToStringMap = {
            {ActionEnum::None, "None"},
            {ActionEnum::OpenVault, "Open Vault"},
            {ActionEnum::CreateVault, "Create Vault"},
            {ActionEnum::ImportCsv, "Import CSV"},
            {ActionEnum::CloseVault, "Close Vault"},
            {ActionEnum::LoadSdVault, "SD Vault"},
            {ActionEnum::LoadNvsVault, "NVS Vault"},
            {ActionEnum::ExportToSd, "Export to SD"},
            {ActionEnum::SelectEntry, "My Passwords"},
            {ActionEnum::CreateEntry, "New Password"},
            {ActionEnum::DeleteEntry, "Del Password"},
            {ActionEnum::SelectField, "Select Field"},
            {ActionEnum::UpdateField, "Update Field"},
            {ActionEnum::SendToUsb, "Send to USB"},
            {ActionEnum::ShowHelp, "Show Help"},
            {ActionEnum::UpdateSettings, "Settings"},
            {ActionEnum::UsbKeyboard, "Keyboard"},
            {ActionEnum::Recorder, "Recorder"}
        };

        auto it = actionToStringMap.find(action);
        return it != actionToStringMap.end() ? I18n::tr(it->second) : "Unknown Action";
    }

    static std::vector<std::string> getActionNames(const std::vector<ActionEnum>& actions) {
        std::vector<std::string> actionNames;
        for (const auto& action : actions) {
            actionNames.push_back(toString(action));
        }
        return actionNames;
    }
};

#endif // ACTION_ENUM_H
