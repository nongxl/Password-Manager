#include <Services/I18nService.h>
#include "EntryController.h"

EntryController::EntryController(IView& display,
                                 IInput& input,
                                 HorizontalSelector& horizontalSelector,
                                 VerticalSelector& verticalSelector,
                                 FieldActionSelector& fieldActionSelector,
                                 ConfirmationSelector& confirmationSelector,
                                 StringPromptSelector& stringPromptSelector,
                                 EntryService& entryService,
                                 CryptoService& cryptoService,
                                 UsbService& usbService,
                                 LedService& ledService,
                                 NvsService& nvsService,
                                 ModelTransformer& modelTransformer)
    : display(display),
      input(input),
      horizontalSelector(horizontalSelector),
      verticalSelector(verticalSelector),
      fieldActionSelector(fieldActionSelector),
      confirmationSelector(confirmationSelector),
      stringPromptSelector(stringPromptSelector),
      entryService(entryService),
      cryptoService(cryptoService),
      usbService(usbService),
      ledService(ledService),
      nvsService(nvsService),
      modelTransformer(modelTransformer) {}

ActionEnum EntryController::actionFieldSelected(Field field) {
    auto action = fieldActionSelector.select(field.getLabel(), field.getValue());

    return action;
}

Entry EntryController::handleEntrySelection() {
    auto entries = entryService.getAllEntries();
    Serial.printf("[EntrySelection] Entry count: %d, VaultName: %s\n", (int)entries.size(), entryService.getVaultName().c_str());

    // Flush any pending keyboard inputs to avoid auto-cancel/auto-enter on transition
    M5Cardputer.update();
    while (M5Cardputer.Keyboard.isPressed() || M5Cardputer.BtnA.isPressed()) {
        M5Cardputer.update();
        delay(10);
    }

    std::reverse(entries.begin(), entries.end()); // last created in first
    auto selectedIndex = verticalSelector.selectWithEntries(entryService.getVaultName(), entries, true, true);
    Serial.printf("[EntrySelection] Selected index: %d\n", selectedIndex);

    if (selectedIndex == -1 || selectedIndex >= (int)entries.size()) {
        return entryService.getEmptyEntry();
    }

    return entries[selectedIndex];
}

Field EntryController::handleFieldSelection(Entry& selectedEntry) {
    auto fieldValues = modelTransformer.toStrings(selectedEntry);
    std::vector<std::string> fieldLabels = {I18n::tr("Title"), I18n::tr("User"), I18n::tr("Mail"), I18n::tr("Pass"), I18n::tr("Web"), I18n::tr("Note")};
    std::vector<std::string> shortcuts = {"T", "U", "M", "P", "W", "N"};
    auto selectedIndex = verticalSelector.select(selectedEntry.getServiceName(), fieldValues, true, false, fieldLabels, shortcuts, true);

    if (selectedIndex == -1) {
        return Field();
    }

    return Field(fieldLabels[selectedIndex], fieldValues[selectedIndex], shortcuts[selectedIndex]);
}

bool EntryController::handleEntryCreation() {
    // Check max saved password
    auto entryCount = entryService.getAllEntries().size();
    auto entryLimit = globalState.getMaxSavedPasswordCount();
    if (entryCount >= entryLimit) {
        display.topBar(I18n::tr("Passwords Limit"), false, false);
        display.subMessage(I18n::tr("Can't save more passwords"), 2000);
        return false;
    }

    auto servicerName = stringPromptSelector.select(I18n::tr("Create a new Entry"), I18n::tr("Enter service name"), "", true, false, true);
    if (servicerName.empty()) {
        return false;
    }

    // Get the last used username
    auto lastUsername = globalState.getLastUsedUsername();
    if (lastUsername.empty()) {
        auto entries = entryService.getAllEntries();

        if (!entries.empty()) {
            std::reverse(entries.begin(), entries.end()); // last created in first
            lastUsername = entries[0].getUsername();
        }
    }

    auto randomPassword = cryptoService.generateRandomString(20);
    auto username = stringPromptSelector.select(I18n::tr("Username or Email"), I18n::tr("Enter username"), lastUsername, false, true, false, 3, true);
    display.subMessage(I18n::tr("Loading..."), 300); // avoid rendering too fast after OK input
    auto password = stringPromptSelector.select(I18n::tr("Account Password"), I18n::tr("Enter password"), randomPassword, false, true, false, 3, true);
    auto notes = stringPromptSelector.select(I18n::tr("Notes (Optionnal)"), I18n::tr("Enter notes (OK to pass)"), "", false, true, false, 0);
    notes = notes.empty() ? "No notes" : notes;

    auto entry = Entry(servicerName, username, password, notes);
    entryService.addEntry(entry);
    globalState.setLastUsedUsername(username);
    display.topBar(I18n::tr("Password added"), false, false);
    display.subMessage(I18n::tr("Successfully created"), 1000);
    return true;
}

bool EntryController::handleEntryUpdate(Entry& entry, Field& field) {
    auto value = stringPromptSelector.select(field.getLabel(), "Modify the value", field.getValue(), false, true);
    if (value == field.getValue()) {
        return false;
    }

    field.setValue(value);
    entryService.updateField(entry, field);
    display.subMessage(I18n::tr("Field updated"), 500);
    if (field.getLabel() == "User") {
        globalState.setLastUsedUsername(field.getValue());
    }

    return true;
}

bool EntryController::handleEntryDeletion() {
    bool entryUpdated = false;

    // Flush any pending keyboard inputs
    M5Cardputer.update();
    while (M5Cardputer.Keyboard.isPressed() || M5Cardputer.BtnA.isPressed()) {
        M5Cardputer.update();
        delay(10);
    }

    while (true) {
        auto entries = entryService.getAllEntries();
        Serial.printf("[EntryDeletion] Total entries: %d\n", (int)entries.size());
        if (entries.empty()) {
            display.subMessage(I18n::tr("No passwords to delete"), 1500);
            break;
        }

        std::reverse(entries.begin(), entries.end()); // last created in first
        auto labels = modelTransformer.toStrings(entries);
        std::vector<std::string> delLabels(labels.size(), "Del");
        auto selectedIndex = verticalSelector.select(I18n::tr("Select to remove"), labels, true, true, delLabels);
        Serial.printf("[EntryDeletion] Selected index: %d\n", selectedIndex);
        if (selectedIndex == -1) {
            break;
        }
        delay(200); // debounce in case of double input
        auto confirmation = confirmationSelector.select(I18n::tr("Erase Password"), I18n::tr("Delete ") + labels[selectedIndex] + " ?");
        if (confirmation) {
            entryService.deleteEntry(entries[selectedIndex]);
            entryUpdated = true;
        }
    }

    if (entryUpdated) {
        display.subMessage(I18n::tr("Saving..."), 0);
    }
    
    return entryUpdated;
}
