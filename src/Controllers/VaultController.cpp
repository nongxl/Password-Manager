#include <M5Cardputer.h>
#include <Services/I18nService.h>
#include "VaultController.h"
#include "Services/CsvService.h"

VaultController::VaultController(IView& display, 
                                 IInput& input, 
                                 HorizontalSelector& horizontalSelector, 
                                 VerticalSelector& verticalSelector,
                                 ConfirmationSelector& confirmationSelector,
                                 StringPromptSelector& stringPromptSelector,
                                 SdService& sdService, 
                                 NvsService& nvsService, 
                                 CategoryService& categoryService, 
                                 EntryService& entryService,
                                 CryptoService& cryptoService,
                                 JsonTransformer& jsonTransformer,
                                 ModelTransformer& modelTransformer)
    : display(display), 
      input(input), 
      horizontalSelector(horizontalSelector), 
      verticalSelector(verticalSelector),
      confirmationSelector(confirmationSelector),
      stringPromptSelector(stringPromptSelector),
      sdService(sdService), 
      nvsService(nvsService), 
      categoryService(categoryService), 
      entryService(entryService),
      cryptoService(cryptoService),
      jsonTransformer(jsonTransformer),
      modelTransformer(modelTransformer) {}

ActionEnum VaultController::actionNoVault() {
    std::vector<ActionEnum> availableActions = {ActionEnum::OpenVault, ActionEnum::CreateVault, ActionEnum::ImportCsv, ActionEnum::UpdateSettings};
    auto actionIcons = {IconEnum::LoadVault, IconEnum::CreateVault, IconEnum::ImportCsv, IconEnum::Settings};
    auto labels = ActionEnumMapper::getActionNames(availableActions);
    auto  iconNames = IconEnumMapper::getIconNames(actionIcons);
    auto selectedIndex = horizontalSelector.select("", labels, "", "", iconNames);

    if (selectedIndex != -1) {
        return availableActions[selectedIndex];
    }

    return ActionEnum::None;
}

ActionEnum VaultController::actionVaultSelected() {
    std::vector<ActionEnum> availableActions = {ActionEnum::SelectEntry, ActionEnum::CreateEntry, ActionEnum::DeleteEntry};
    auto actionIcons = {IconEnum::SelectEntry, IconEnum::AddEntry, IconEnum::DeleteEntry};
    auto labels = ActionEnumMapper::getActionNames(availableActions);
    auto iconNames = IconEnumMapper::getIconNames(actionIcons);

    auto confirmation = false;
    while (!confirmation) {
        auto selectedIndex = horizontalSelector.select("", labels, "", "", iconNames);
        if (selectedIndex != -1) {
            return availableActions[selectedIndex];
        }

        if (globalState.getVaultIsLocked()) {
            confirmation = true;
        } else  {
            confirmation = confirmationSelector.select(I18n::tr("Back to the Menu"), I18n::tr("Close the vault ?"));
        }
    }

    return ActionEnum::None;
}


bool VaultController::handleVaultCreation() {
    // Check SD card
    display.topBar(I18n::tr("Create a new vault"), false, false);
    display.subMessage(I18n::tr("Loading..."), 500);
    if (!sdService.begin()) {
        display.subMessage(I18n::tr("SD card not found"), 2000);
        return false;
    }

    // Get a vault name
    auto vaultName = stringPromptSelector.select(I18n::tr("Create a new vault"), I18n::tr("Enter the vault name"), "", true, false, true);
    if (vaultName.empty()) {
        return false; // back button hits
    }

    // Verify if a vault file with this name exists
    auto vaultPath = globalState.getDefaultVaultPath() + "/" + vaultName + ".vault";
    if (sdService.isFile(vaultPath)) {
        auto confirmation = confirmationSelector.select(I18n::tr("Vault already exists"), I18n::tr("Erase the vault ?"));
        if (!confirmation) {
            return false;
        }
    }

    // Get the password
    std::string pass1 = "";
    std::string pass2 = "";
    do {
        pass1 = stringPromptSelector.select(I18n::tr("Vault Password"), I18n::tr("Enter master password"), "", false, true);
        pass2 = stringPromptSelector.select(I18n::tr("Repeat Password"), I18n::tr("Repeat master password"), "", false, true);
        if (pass1 != pass2) {display.subMessage(I18n::tr("Do not match"), 2000);}
    } while (pass1 != pass2);
    

    // Encrypt empty json struct
    display.subMessage(I18n::tr("Creating vault..."), 0);
    auto salt = cryptoService.generateSalt(globalState.getSaltSize());
    auto jsonEmpty = jsonTransformer.emptyJsonStructure();
    auto checksum = cryptoService.generateChecksum(jsonEmpty, globalState.getChecksumSize());
    auto jsonEncrypted = cryptoService.encryptWithPassphrase(jsonEmpty, pass1, salt);

    // Create VaultFile to handle data
    VaultFile vault = VaultFile(vaultPath, {});
    vault.setSalt(salt);
    vault.setChecksum(checksum);
    vault.setEncryptedData(jsonEncrypted);
    entryService.setContainerName(vaultName);

    // Save to SD card
    sdService.begin();
    sdService.ensureDirectory(globalState.getDefaultVaultPath());
    auto confirmation = sdService.writeBinaryFile(vaultPath, vault.getData());
    sdService.close();
    if (!confirmation) {
        return false;
    }
    // New content in this directory, remove cached elements
    sdService.removeCachedPath(globalState.getDefaultVaultPath());

    // Update state
    globalState.setLoadedVaultPassword(pass1);
    globalState.setLoadedVaultPath(vaultPath);
    return true;
}

bool VaultController::handleVaultSave() {
    // Verify if a vault is loaded
    auto loadedVaultPath = globalState.getLoadedVaultPath();
    auto loadedVaultPassword = globalState.getLoadedVaultPassword();
    if (loadedVaultPath.empty() || loadedVaultPassword.empty()) {
        display.subMessage(I18n::tr("No vault loaded"), 2000);
        return false;
    }

    // Get up to date data
    auto entries = entryService.getAllEntries();
    auto categories = categoryService.getAllCategories();

    // transform to JSON
    auto jsonData = jsonTransformer.mergeEntriesAndCategoriesToJson(entries, categories);

    // Free entries and categories memory early
    entries.clear(); entries.shrink_to_fit();
    categories.clear(); categories.shrink_to_fit();

    // Generate NEW salt for this save (enhances security and avoids SD read)
    auto salt = cryptoService.generateSalt(globalState.getSaltSize());

    // Calculate data checksum
    auto checksum = cryptoService.generateChecksum(jsonData, globalState.getChecksumSize());

    // Encrypt data
    auto encryptedData = cryptoService.encryptWithPassphrase(jsonData, loadedVaultPassword, salt);

    // Free JSON string early
    jsonData.clear(); jsonData.shrink_to_fit();

    // Construct final binary payload directly
    std::vector<uint8_t> finalData;
    finalData.reserve(salt.size() + checksum.size() + encryptedData.size());
    finalData.insert(finalData.end(), salt.begin(), salt.end());
    finalData.insert(finalData.end(), checksum.begin(), checksum.end());
    finalData.insert(finalData.end(), encryptedData.begin(), encryptedData.end());

    // Free encryptedData early
    encryptedData.clear(); encryptedData.shrink_to_fit();

    // Save
    sdService.begin();
    auto confirmation = sdService.writeBinaryFile(loadedVaultPath, finalData);
    sdService.close();

    if (!confirmation) {
        display.subMessage(I18n::tr("Failed to save vault"), 2000);
        return false;
    }

    return true;
}

bool VaultController::handleVaultLoading() {
    // Loading method
    std::vector<ActionEnum> availableActions = {ActionEnum::LoadSdVault};
    std::vector<IconEnum> actionIcons = {IconEnum::SdCard};
    auto actionLabels = ActionEnumMapper::getActionNames(availableActions);
    auto iconNames = IconEnumMapper::getIconNames(actionIcons);

    auto selectedIndex = horizontalSelector.select("", actionLabels, "", "", iconNames);
    if (selectedIndex == -1) {
        return false;
    }

    auto action = availableActions[selectedIndex];
    switch (action) {
        case ActionEnum::LoadSdVault:
            return loadSdVault();
    }
    return false;
}

bool VaultController::loadSdVault() {
    display.topBar(I18n::tr("Load the SD card"), false, false);
    display.subMessage(I18n::tr("Loading..."), 500);
    if (!sdService.begin()) {
        display.subMessage(I18n::tr("SD card not found"), 2000);
        return false;
    }

    // Check path
    std::string currentPath = nvsService.getString(globalState.getNvsLastUsedVaultPath());
    currentPath = sdService.isDirectory(currentPath) ? currentPath : "";
    if (currentPath.empty()) {
        auto defaultPath = globalState.getDefaultVaultPath();
        currentPath = sdService.ensureDirectory(defaultPath) ? defaultPath : "/";
    }
    
    // Explore folder to find a .vault file
    std::vector<std::string> elementNames;
    do {
        // Current path is a file
        if (sdService.isFile(currentPath)) {
            if (sdService.validateVaultFile(currentPath)) {
                if (loadDataFromEncryptedFile(currentPath)) {
                    display.subMessage(I18n::tr("Loaded successfully"), 2000);
                    return true;
                } else {
                    display.subMessage(I18n::tr("Invalid Password"), 2000);    
                }
            } else {
                display.subMessage(I18n::tr("Invalid File"), 2000);
            }
            
            // Not a valid file, revert to directory
            currentPath = sdService.getParentDirectory(currentPath);
            currentPath = currentPath.empty() ? "/" : currentPath;
        }
        
        // Load Elements
        display.subMessage(I18n::tr("Loading..."), 0);
        elementNames = sdService.getCachedDirectoryElements(currentPath);
        if (elementNames.empty()) {
            display.subMessage(I18n::tr("No elements found"), 2000);
            currentPath = sdService.getParentDirectory(currentPath);
            continue;
        }

        // Select Element
        uint16_t selectedIndex = verticalSelector.select(currentPath, elementNames, true, true, {} ,{}, false, false);
        if (selectedIndex >= elementNames.size()) {
            if (currentPath == "/") {
                sdService.close(); // return was made at root level
                return false;
            }
            currentPath = sdService.getParentDirectory(currentPath);

        } else if (!currentPath.empty() && currentPath.back() != '/') {
            currentPath += "/";
        }

        currentPath += elementNames[selectedIndex];
    } while (true);
}

bool VaultController::loadDataFromEncryptedFile(std::string path) {
    auto vaultBinary = sdService.readBinaryFile(path);
    
    auto password = stringPromptSelector.select(I18n::tr("Open encrypted vault"), I18n::tr("Enter master password"), "", false, true, false);
    display.subMessage(I18n::tr("Loading..."), 0);
    
    size_t saltSize = globalState.getSaltSize();
    size_t checksumSize = globalState.getChecksumSize();
    if (vaultBinary.size() <= saltSize + checksumSize) {
        return false;
    }
    
    std::vector<uint8_t> salt(vaultBinary.begin(), vaultBinary.begin() + saltSize);
    std::vector<uint8_t> savedChecksum(vaultBinary.begin() + saltSize, vaultBinary.begin() + saltSize + checksumSize);
    std::vector<uint8_t> encryptedData(vaultBinary.begin() + saltSize + checksumSize, vaultBinary.end());
    
    // Clear raw binary file from heap immediately
    vaultBinary.clear();
    vaultBinary.shrink_to_fit();
    
    // Bad password
    auto decryptedData = cryptoService.decryptWithPassphrase(encryptedData, password, salt);

    // Clear encrypted raw data vector from RAM immediately after decryption
    encryptedData.clear();
    encryptedData.shrink_to_fit();
    if (decryptedData.empty()) {
        return false;
    }

    // Bad password or salt
    auto dataChecksum = cryptoService.generateChecksum(decryptedData, globalState.getChecksumSize());
    if (savedChecksum != dataChecksum) {
        return false;
    }

    auto vaultName = sdService.getFileName(path);
    std::vector<Entry> entries;
    std::vector<Category> categories;
    jsonTransformer.extractEntriesAndCategoriesFromJson(decryptedData, entries, categories);

    // Free decrypted string memory immediately
    decryptedData.clear();
    decryptedData.shrink_to_fit();

    entryService.setEntries(entries);
    entryService.setContainerName(vaultName);
    categoryService.setCategories(categories);
    globalState.setLoadedVaultPassword(password);
    globalState.setLoadedVaultPath(path);

    auto parentDir = sdService.getParentDirectory(path);
    nvsService.saveString(globalState.getNvsLastUsedVaultPath(), parentDir);

    return true;
}

bool VaultController::handleCsvImport() {
    Serial.println("[Import CSV] Starting handleCsvImport...");
    display.topBar(I18n::tr("Import CSV File"), false, false);
    display.subMessage(I18n::tr("Loading SD..."), 500);
    if (!sdService.begin()) {
        Serial.println("[Import CSV] ERROR: SD card not found!");
        display.subMessage(I18n::tr("SD card not found"), 2000);
        return false;
    }

    std::string currentPath = "/";
    sdService.removeCachedPath("/");
    std::vector<std::string> elementNames;
    std::string selectedCsvPath = "";

    do {
        if (sdService.isFile(currentPath)) {
            Serial.printf("[Import CSV] Selected file path: %s (Ext: %s)\n", currentPath.c_str(), sdService.getFileExt(currentPath).c_str());
            if (sdService.getFileExt(currentPath) == "csv") {
                selectedCsvPath = currentPath;
                break;
            } else {
                display.subMessage(I18n::tr("Not a .csv file"), 1500);
            }
            currentPath = sdService.getParentDirectory(currentPath);
            currentPath = currentPath.empty() ? "/" : currentPath;
        }

        display.subMessage(I18n::tr("Loading..."), 0);
        elementNames = sdService.getCachedDirectoryElements(currentPath);
        if (elementNames.empty()) {
            display.subMessage(I18n::tr("No files found"), 1500);
            currentPath = sdService.getParentDirectory(currentPath);
            currentPath = currentPath.empty() ? "/" : currentPath;
            continue;
        }

        uint16_t selectedIndex = verticalSelector.select(I18n::tr("Select CSV"), elementNames, true, true, {}, {}, false, false);
        if (selectedIndex >= elementNames.size()) {
            if (currentPath == "/") {
                sdService.close();
                return false;
            }
            currentPath = sdService.getParentDirectory(currentPath);
            currentPath = currentPath.empty() ? "/" : currentPath;
        } else if (!currentPath.empty() && currentPath.back() != '/') {
            currentPath += "/";
            currentPath += elementNames[selectedIndex];
        } else {
            currentPath += elementNames[selectedIndex];
        }
    } while (true);

    std::string vaultName = sdService.getFileName(selectedCsvPath);
    if (vaultName.empty()) vaultName = "ImportedVault";

    std::string defaultPath = globalState.getDefaultVaultPath();
    std::string vaultPath = defaultPath + "/" + vaultName + ".vault";
    
    // Check both default path and root directory for existing vault
    bool existsInDefault = sdService.isFile(vaultPath);
    bool existsInRoot = sdService.isFile("/" + vaultName + ".vault");
    if (!existsInDefault && existsInRoot) {
        vaultPath = "/" + vaultName + ".vault";
    }

    bool vaultExists = existsInDefault || existsInRoot;
    Serial.printf("[Import CSV] CSV path: %s, vaultName: %s, vaultPath: %s, exists: %s\n", 
                  selectedCsvPath.c_str(), vaultName.c_str(), vaultPath.c_str(), vaultExists ? "YES" : "NO");

    if (vaultExists) {
        auto confirmation = confirmationSelector.select(I18n::tr("Vault exists"), I18n::tr("Overwrite ") + vaultName + ".vault ?");
        if (!confirmation) {
            sdService.close();
            return false;
        }

        // Prompt password first (before loading vault binary)
        std::string verifyPassword = "";
        if (globalState.getLoadedVaultPath() == vaultPath && !globalState.getLoadedVaultPassword().empty()) {
            verifyPassword = globalState.getLoadedVaultPassword();
        } else {
            verifyPassword = stringPromptSelector.select(I18n::tr("Security Check"), I18n::tr("Enter current vault pwd"), "", false, true, false);
        }

        if (verifyPassword.empty()) {
            sdService.close();
            return false;
        }

        // Load vault binary and manually slice (avoid VaultFile double-copy)
        display.subMessage(I18n::tr("Verifying..."), 0);
        auto oldVaultBinary = sdService.readBinaryFile(vaultPath);
        Serial.printf("[Import CSV] Vault binary: %d bytes\n", (int)oldVaultBinary.size());

        bool isValid = false;
        if (!oldVaultBinary.empty()) {
            size_t saltSize = globalState.getSaltSize();
            size_t checksumSize = globalState.getChecksumSize();

            if (oldVaultBinary.size() > saltSize + checksumSize) {
                // Slice directly from binary - NO VaultFile copy
                std::vector<uint8_t> oldSalt(oldVaultBinary.begin(), oldVaultBinary.begin() + saltSize);
                std::vector<uint8_t> oldChecksum(oldVaultBinary.begin() + saltSize, oldVaultBinary.begin() + saltSize + checksumSize);
                std::vector<uint8_t> oldEncrypted(oldVaultBinary.begin() + saltSize + checksumSize, oldVaultBinary.end());

                // Free original binary immediately - now only 3 slices (~1x) remain
                oldVaultBinary.clear();
                oldVaultBinary.shrink_to_fit();

                Serial.printf("[Import CSV] salt=%d chk=%d enc=%d\n",
                              (int)oldSalt.size(), (int)oldChecksum.size(), (int)oldEncrypted.size());

                try {
                    auto oldDecrypted = cryptoService.decryptWithPassphrase(oldEncrypted, verifyPassword, oldSalt);
                    oldEncrypted.clear(); oldEncrypted.shrink_to_fit();
                    oldSalt.clear(); oldSalt.shrink_to_fit();

                    if (!oldDecrypted.empty()) {
                        auto calcChecksum = cryptoService.generateChecksum(oldDecrypted, globalState.getChecksumSize());
                        oldDecrypted.clear(); oldDecrypted.shrink_to_fit();
                        isValid = (calcChecksum == oldChecksum);
                        Serial.printf("[Import CSV] Checksum match: %s\n", isValid ? "YES" : "NO");
                    } else {
                        Serial.println("[Import CSV] Decrypted empty");
                    }
                } catch (...) {
                    Serial.println("[Import CSV] Decryption exception");
                }
            }
        }

        if (!isValid) {
            display.subMessage(I18n::tr("Wrong Password!"), 2000);
            sdService.close();
            return false;
        }
    }

    // Now read CSV from SD card (This guarantees the lowest RAM usage during verification)
    Serial.printf("[Import CSV] Reading selected CSV file: %s\n", selectedCsvPath.c_str());
    display.subMessage(I18n::tr("Reading CSV..."), 300);
    std::string csvContent = sdService.readFile(selectedCsvPath);

    if (csvContent.empty()) {
        Serial.println("[Import CSV] ERROR: CSV file content is empty!");
        sdService.close();
        display.subMessage(I18n::tr("Empty CSV File"), 2000);
        return false;
    }

    auto importedEntries = CsvService::parseCsvContent(csvContent);
    csvContent.clear();
    csvContent.shrink_to_fit();

    if (importedEntries.empty()) {
        Serial.println("[Import CSV] ERROR: No valid entries parsed from CSV!");
        sdService.close();
        display.subMessage(I18n::tr("No valid entries"), 2000);
        return false;
    }

    std::string pass1 = "";
    std::string pass2 = "";
    do {
        pass1 = stringPromptSelector.select(I18n::tr("New Vault Password"), I18n::tr("Enter new master pwd"), "", false, true, false);
        pass2 = stringPromptSelector.select(I18n::tr("Repeat Password"), I18n::tr("Repeat new master pwd"), "", false, true, false);
        if (pass1 != pass2) { display.subMessage(I18n::tr("Do not match"), 2000); }
    } while (pass1 != pass2);

    display.subMessage(I18n::tr("Encrypting Vault..."), 0);

    auto salt = cryptoService.generateSalt(globalState.getSaltSize());
    auto jsonData = jsonTransformer.mergeEntriesAndCategoriesToJson(importedEntries, {});

    // Save entries to entryService NOW, before clearing importedEntries
    entryService.setEntries(importedEntries);
    entryService.setContainerName(vaultName);
    std::vector<Category> emptyCategories;
    categoryService.setCategories(emptyCategories);

    // Clear importedEntries memory after building JSON and copying to entryService
    importedEntries.clear();
    importedEntries.shrink_to_fit();

    auto checksum = cryptoService.generateChecksum(jsonData, globalState.getChecksumSize());
    auto jsonEncrypted = cryptoService.encryptWithPassphrase(jsonData, pass1, salt);

    // Release unencrypted json string memory
    jsonData.clear();
    jsonData.shrink_to_fit();

    // Construct final binary payload directly to avoid VaultFile copies
    std::vector<uint8_t> finalData;
    finalData.reserve(salt.size() + checksum.size() + jsonEncrypted.size());
    finalData.insert(finalData.end(), salt.begin(), salt.end());
    finalData.insert(finalData.end(), checksum.begin(), checksum.end());
    finalData.insert(finalData.end(), jsonEncrypted.begin(), jsonEncrypted.end());

    // Release jsonEncrypted vector RAM
    jsonEncrypted.clear();
    jsonEncrypted.shrink_to_fit();

    if (!sdService.getSdState()) {
        sdService.begin();
    }
    auto defaultVaultFolder = globalState.getDefaultVaultPath();
    sdService.ensureDirectory(defaultVaultFolder);
    auto ok = sdService.writeBinaryFile(vaultPath, finalData);
    sdService.close();

    if (!ok) {
        display.subMessage(I18n::tr("Failed to save vault"), 2000);
        return false;
    }

    sdService.removeCachedPath(globalState.getDefaultVaultPath());
    globalState.setLoadedVaultPassword(pass1);
    globalState.setLoadedVaultPath(vaultPath);

    auto parentDir = sdService.getParentDirectory(vaultPath);
    nvsService.saveString(globalState.getNvsLastUsedVaultPath(), parentDir);

    display.topBar(vaultName, false, false);
    display.subMessage(I18n::tr("CSV Imported!"), 1200);

    Serial.printf("[Import CSV] Finished successfully. Saved %d entries to entryService.\n", (int)importedEntries.size());

    // Flush key buffer: wait until user releases all keys/buttons to prevent double-triggering next screens
    M5Cardputer.update();
    while (M5Cardputer.Keyboard.isPressed() || M5Cardputer.BtnA.isPressed()) {
        M5Cardputer.update();
        delay(10);
    }
    // Additional small delay and update to let OS/hardware state stabilize
    for (int i = 0; i < 10; i++) {
        M5Cardputer.update();
        delay(10);
    }

    return true;
}