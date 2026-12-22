#include <Services/I18nService.h>
#include "EntryController.h"
#include "Services/EntryStore.h"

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
    auto& store = EntryStore::getInstance();
    const auto& idx = store.index();
    log_e("[EntrySelection] count=%u vault=%s heap=%u max=%u",
          (unsigned int)idx.size(), entryService.getVaultName().c_str(),
          (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());

    // Build lightweight name list only (~3KB for 145 entries)
    std::vector<std::string> labels;
    labels.reserve(idx.size());
    for (const auto& item : idx) {
        labels.push_back(item.serviceName);
    }

    // Flush any pending keyboard inputs to avoid auto-cancel/auto-enter on transition
    M5Cardputer.update();
    while (M5Cardputer.Keyboard.isPressed() || M5Cardputer.BtnA.isPressed()) {
        M5Cardputer.update();
        delay(10);
    }

    auto selectedIndex = verticalSelector.select(entryService.getVaultName(), labels, true, true);
    log_e("[EntrySelection] Selected index: %d", selectedIndex);

    if (selectedIndex == -1 || selectedIndex >= (int)idx.size()) {
        selectedEntryIndex_ = static_cast<size_t>(-1);
        return entryService.getEmptyEntry();
    }

    selectedEntryIndex_ = static_cast<size_t>(selectedIndex);
    Entry selected;
    if (!store.readEntry(selectedEntryIndex_, selected)) {
        selectedEntryIndex_ = static_cast<size_t>(-1);
        return entryService.getEmptyEntry();
    }
    return selected;
}

Field EntryController::handleFieldSelection(Entry& selectedEntry) {
    auto fieldValues = modelTransformer.toStrings(selectedEntry);
    std::vector<std::string> fieldLabels = {I18n::tr("Title"), I18n::tr("User"), I18n::tr("Pass"), I18n::tr("Mail"), I18n::tr("Web"), I18n::tr("Note")};
    std::vector<std::string> shortcuts = {"T", "U", "P", "M", "W", "N"};
    auto selectedIndex = verticalSelector.select(selectedEntry.getServiceName(), fieldValues, true, false, fieldLabels, shortcuts, true);

    if (selectedIndex == -1) {
        return Field();
    }

    return Field(fieldLabels[selectedIndex], fieldValues[selectedIndex], shortcuts[selectedIndex]);
}

bool EntryController::handleEntryCreation() {
    // Check max saved password
    auto entryCount = EntryStore::getInstance().count();
    auto entryLimit = globalState.getMaxSavedPasswordCount();
    if (entryCount >= entryLimit) {
        display.topBar(I18n::tr("Passwords Limit"), false, false);
        display.subMessage(I18n::tr("Can't save more passwords"), 2000);
        return false;
    }

    auto title = stringPromptSelector.select(I18n::tr("Create a new Entry"), I18n::tr("Title"), "", true, false, true);
    if (title.empty()) {
        return false;
    }

    // Get the last used username
    auto lastUsername = globalState.getLastUsedUsername();
    if (lastUsername.empty() && entryCount > 0) {
        Entry lastEntry;
        if (EntryStore::getInstance().readEntry(entryCount - 1, lastEntry)) {
            lastUsername = lastEntry.getUsername();
        }
    }

    auto randomPassword = cryptoService.generateRandomString(20);
    auto username = stringPromptSelector.select(I18n::tr("Username or Email"), I18n::tr("Enter username"), lastUsername, false, true, false, 3, true);
    display.subMessage(I18n::tr("Loading..."), 300); // avoid rendering too fast after OK input
    auto password = stringPromptSelector.select(I18n::tr("Account Password"), I18n::tr("Enter password"), randomPassword, false, true, false, 3, true);
    auto notes = stringPromptSelector.select(I18n::tr("Notes (Optionnal)"), I18n::tr("Enter notes (OK to pass)"), "", false, true, false, 0);
    notes = notes.empty() ? "No notes" : notes;

    auto entry = Entry(title, username, password, notes);
    EntryStore::getInstance().addEntry(entry);
    globalState.setLastUsedUsername(username);
    display.topBar(I18n::tr("Password added"), false, false);
    display.subMessage(I18n::tr("Successfully created"), 1000);
    return true;
}

bool EntryController::handleEntryUpdate(Entry& entry, Field& field) {
    auto value = stringPromptSelector.select(field.getLabel(), I18n::tr("Modify the value"), field.getValue(), false, true);
    if (value == field.getValue()) {
        return false;
    }

    field.setValue(value);
    const std::string& fieldName = field.getLabel();
    if (fieldName == "Title" || fieldName == "标题") {
        entry.setServiceName(value);
    } else if (fieldName == "User" || fieldName == "账号") {
        entry.setUsername(value);
    } else if (fieldName == "Mail" || fieldName == "邮箱") {
        entry.setEmail(value);
    } else if (fieldName == "Pass" || fieldName == "密码") {
        entry.setPassword(value);
    } else if (fieldName == "Web" || fieldName == "网址") {
        entry.setWebsite(value);
    } else if (fieldName == "Note" || fieldName == "备注") {
        entry.setNotes(value);
    }
    auto& store = EntryStore::getInstance();
    bool updated = false;
    if (selectedEntryIndex_ < store.count()) {
        updated = store.updateEntry(selectedEntryIndex_, entry);
    }
    if (!updated) {
        updated = store.updateEntryById(entry.getId(), entry);
    }
    display.subMessage(I18n::tr("Field updated"), 250);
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
        auto& store = EntryStore::getInstance();
        const auto& idx = store.index();
        log_e("[EntryDeletion] Total entries: %u heap=%u max=%u",
              (unsigned int)idx.size(), (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
        if (idx.empty()) {
            display.subMessage(I18n::tr("No passwords to delete"), 1500);
            break;
        }

        std::vector<std::string> labels;
        labels.reserve(idx.size());
        for (const auto& item : idx) {
            labels.push_back(item.serviceName);
        }
        std::vector<std::string> delLabels(labels.size(), "Del");
        auto selectedIndex = verticalSelector.select(I18n::tr("Select to remove"), labels, true, true, delLabels);
        log_e("[EntryDeletion] Selected index: %d", selectedIndex);
        if (selectedIndex == -1) {
            break;
        }
        delay(200); // debounce in case of double input
        auto confirmation = confirmationSelector.select(I18n::tr("Erase Password"), I18n::tr("Delete ") + labels[selectedIndex] + " ?");
        if (confirmation) {
            store.deleteEntry(static_cast<size_t>(selectedIndex));
            entryUpdated = true;
        }
    }

    if (entryUpdated) {
        display.subMessage(I18n::tr("Saving..."), 0);
    }
    
    return entryUpdated;
}
