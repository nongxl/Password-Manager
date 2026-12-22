#include <M5Cardputer.h>
#include <Services/I18nService.h>
#include "VaultController.h"
#include "Services/CsvService.h"
#include "Services/EntryStore.h"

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
    std::vector<ActionEnum> availableActions = {
        ActionEnum::OpenVault,
        ActionEnum::CreateVault,
        ActionEnum::ImportCsv,
        ActionEnum::UsbKeyboard,
        ActionEnum::Recorder,
        ActionEnum::UpdateSettings
    };
    auto actionIcons = {
        IconEnum::LoadVault,
        IconEnum::CreateVault,
        IconEnum::ImportCsv,
        IconEnum::Keyboard,
        IconEnum::Recorder,
        IconEnum::Settings
    };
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
    std::vector<IconEnum> actionIcons = {IconEnum::SelectEntry, IconEnum::AddEntry, IconEnum::DeleteEntry};
    if (globalState.getLoadedVaultIsNvs()) {
        availableActions.push_back(ActionEnum::ExportToSd);
        actionIcons.push_back(IconEnum::SdCard);
    }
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

    // Release vault entries, categories and master password immediately when closing vault
    EntryStore::getInstance().clear();
    globalState.clearLoadedVaultPassword();
    globalState.setLoadedVaultPath("");
    globalState.setLoadedVaultIsNvs(false);
    std::vector<Entry> emptyEntries;
    entryService.setEntries(emptyEntries);
    std::vector<Category> emptyCategories;
    categoryService.setCategories(emptyCategories);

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

    // Get the password (enforce minimum 8 characters for new vaults)
    constexpr size_t MIN_MASTER_PASSWORD_LEN = 8;
    std::string pass1 = "";
    std::string pass2 = "";
    do {
        if (!pass1.empty()) CryptoService::secureZero(&pass1[0], pass1.size());
        if (!pass2.empty()) CryptoService::secureZero(&pass2[0], pass2.size());
        pass1 = stringPromptSelector.select(I18n::tr("Vault Password"), I18n::tr("Enter master pwd (8+)"), "", false, true, false, MIN_MASTER_PASSWORD_LEN);
        pass2 = stringPromptSelector.select(I18n::tr("Repeat Password"), I18n::tr("Repeat master pwd (8+)"), "", false, true, false, MIN_MASTER_PASSWORD_LEN);
        if (pass1 != pass2) {display.subMessage(I18n::tr("Do not match"), 2000);}
    } while (pass1 != pass2);
    if (!pass2.empty()) {
        CryptoService::secureZero(&pass2[0], pass2.size());
        pass2.clear();
    }

    // Encrypt empty json struct using AES-256-GCM (PMV2)
    display.subMessage(I18n::tr("Creating vault..."), 0);
    auto jsonEmpty = jsonTransformer.emptyJsonStructure();
    std::vector<uint8_t> finalData;
    if (!cryptoService.encryptVaultV2(jsonEmpty, pass1, finalData)) {
        if (!pass1.empty()) CryptoService::secureZero(&pass1[0], pass1.size());
        display.subMessage("Encrypt failed", 2000);
        return false;
    }
    entryService.setContainerName(vaultName);

    // Save to SD card
    sdService.begin();
    sdService.ensureDirectory(globalState.getDefaultVaultPath());
    auto confirmation = sdService.writeBinaryFile(vaultPath, finalData);
    sdService.close();
    if (!confirmation) {
        if (!pass1.empty()) CryptoService::secureZero(&pass1[0], pass1.size());
        return false;
    }
    // New content in this directory, remove cached elements
    sdService.removeCachedPath(globalState.getDefaultVaultPath());

    // Update state
    globalState.setLoadedVaultPassword(pass1);
    if (!pass1.empty()) CryptoService::secureZero(&pass1[0], pass1.size());
    globalState.setLoadedVaultPath(vaultPath);
    globalState.setLoadedVaultIsNvs(false);
    return true;
}

bool VaultController::handleVaultSave() {
    // Verify if a vault is loaded
    auto loadedVaultPath = globalState.getLoadedVaultPath();
    auto loadedVaultPassword = globalState.getLoadedVaultPassword();
    bool isNvsVault = globalState.getLoadedVaultIsNvs();
    if ((!isNvsVault && loadedVaultPath.empty()) || loadedVaultPassword.empty()) {
        display.subMessage(I18n::tr("No vault loaded"), 2000);
        return false;
    }

    // Stream entries straight from SPIFFS EntryStore into JSON (no full Entry vector in RAM)
    auto categories = categoryService.getAllCategories();
    std::string jsonData;
    if (!EntryStore::getInstance().exportToJson(jsonData, categories)) {
        display.subMessage(I18n::tr("Out of memory"), 2000);
        return false;
    }

    // Free categories copy early
    categories.clear(); categories.shrink_to_fit();

    // Encrypt using AES-256-GCM (PMV2) with a fresh salt, nonce, and 100k PBKDF2 iterations
    std::vector<uint8_t> finalData;
    bool ok = cryptoService.encryptVaultV2(jsonData, loadedVaultPassword, finalData);

    // Zeroize local password copy and JSON string early
    if (!loadedVaultPassword.empty()) {
        CryptoService::secureZero(&loadedVaultPassword[0], loadedVaultPassword.size());
        loadedVaultPassword.clear();
    }
    CryptoService::secureZero(&jsonData[0], jsonData.size());
    jsonData.clear(); jsonData.shrink_to_fit();

    if (!ok) {
        display.subMessage("Encrypt failed", 2000);
        return false;
    }

    // Save
    bool confirmation = false;
    if (isNvsVault) {
        confirmation = nvsService.saveBytes(globalState.getNvsVaultData(), finalData);
    } else {
        sdService.begin();
        confirmation = sdService.writeBinaryFile(loadedVaultPath, finalData);
        sdService.close();
    }

    if (!confirmation) {
        display.subMessage(I18n::tr("Failed to save vault"), 2000);
        return false;
    }

    return true;
}

bool VaultController::handleExportNvsToSd() {
    display.topBar(I18n::tr("Export to SD"), false, false);
    display.subMessage(I18n::tr("Loading..."), 300);

    auto vaultBinary = nvsService.getBytes(globalState.getNvsVaultData());
    if (vaultBinary.empty()) {
        display.subMessage(I18n::tr("No vault in NVS"), 2000);
        return false;
    }

    if (!sdService.begin()) {
        display.subMessage(I18n::tr("SD card not found"), 2000);
        return false;
    }

    auto vaultName = nvsService.getString(globalState.getNvsVaultName(), "nvs_vault");
    if (vaultName.empty()) {
        vaultName = "nvs_vault";
    }

    auto defaultDir = globalState.getDefaultVaultPath();
    auto vaultPath = defaultDir + "/" + vaultName + ".vault";

    if (sdService.isFile(vaultPath)) {
        if (!confirmationSelector.select(I18n::tr("Vault exists"), I18n::tr("Overwrite ") + vaultName + ".vault ?")) {
            sdService.close();
            return false;
        }
    }

    display.subMessage(I18n::tr("Saving..."), 0);
    sdService.ensureDirectory(defaultDir);
    bool ok = sdService.writeBinaryFile(vaultPath, vaultBinary);
    sdService.close();

    if (!ok) {
        display.subMessage(I18n::tr("Failed to save vault"), 2000);
        return false;
    }

    sdService.removeCachedPath(defaultDir);
    display.subMessage(I18n::tr("Exported to SD"), 1500);
    return true;
}

bool VaultController::handleVaultLoading() {
    // Loading method
    std::vector<ActionEnum> availableActions = {ActionEnum::LoadNvsVault, ActionEnum::LoadSdVault};
    std::vector<IconEnum> actionIcons = {IconEnum::LoadVault, IconEnum::SdCard};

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
        case ActionEnum::LoadNvsVault:
            return loadNvsVault();
        default:
            return false;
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

bool VaultController::loadVaultFromBinary(std::vector<uint8_t>& vaultBinary, std::string vaultName, const std::string& password) {
    size_t saltSize = globalState.getSaltSize();
    size_t checksumSize = globalState.getChecksumSize();
    std::string decryptedData;
    bool isLegacyV1 = false;
    if (CryptoService::isVaultV2(vaultBinary)) {
        log_e("[Vault] load start (PMV2): bin=%uB heap=%u max=%u",
              (unsigned int)vaultBinary.size(), (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
        bool ok = cryptoService.decryptVaultV2(vaultBinary, password, decryptedData);
        vaultBinary.clear();
        vaultBinary.shrink_to_fit();
        if (!ok || decryptedData.empty()) {
            display.subMessage("Decrypt failed", 2000);
            return false;
        }
    } else {
        isLegacyV1 = true;
        if (vaultBinary.size() <= saltSize + checksumSize) {
            display.subMessage("File too short", 2000);
            return false;
        }

        std::vector<uint8_t> salt(vaultBinary.begin(), vaultBinary.begin() + saltSize);
        std::vector<uint8_t> savedChecksum(vaultBinary.begin() + saltSize, vaultBinary.begin() + saltSize + checksumSize);
        // Erase header in-place without shrink_to_fit (avoids reallocating a second ~38KB contiguous buffer)
        vaultBinary.erase(vaultBinary.begin(), vaultBinary.begin() + saltSize + checksumSize);

        log_e("[Vault] load start (v1 legacy): bin=%uB heap=%u max=%u",
              (unsigned int)vaultBinary.size(), (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());

        try {
            decryptedData = cryptoService.decryptWithPassphrase(vaultBinary, password, salt);
        } catch (const std::exception& e) {
            log_e("[Vault] decrypt error: %s heap=%u max=%u",
                  e.what(), (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
            vaultBinary.clear();
            vaultBinary.shrink_to_fit();
            return false;
        }

        // Clear encrypted raw data vector from RAM immediately after decryption
        vaultBinary.clear();
        vaultBinary.shrink_to_fit();
        log_e("[Vault] decrypt ok: dec=%uB heap=%u max=%u",
              (unsigned int)decryptedData.size(), (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
        if (decryptedData.empty()) {
            display.subMessage("Decrypt empty", 2000);
            return false;
        }

        // Bad password or salt
        auto dataChecksum = cryptoService.generateChecksum(decryptedData, globalState.getChecksumSize());
        if (savedChecksum != dataChecksum) {
            CryptoService::secureZero(&decryptedData[0], decryptedData.size());
            display.subMessage("Checksum mismatch", 2000);
            return false;
        }
    }

    // Index entries directly into encrypted SPIFFS EntryStore (only serviceName/offset/length kept in RAM)
    if (!EntryStore::getInstance().loadFromPlainJson(decryptedData)) {
        CryptoService::secureZero(&decryptedData[0], decryptedData.size());
        display.subMessage("SPIFFS index failed", 2000);
        return false;
    }

    // Zeroize and free decrypted string memory immediately
    CryptoService::secureZero(&decryptedData[0], decryptedData.size());
    decryptedData.clear();
    decryptedData.shrink_to_fit();

    std::vector<Entry> emptyEntries;
    entryService.setEntries(emptyEntries);
    entryService.setContainerName(vaultName);
    std::vector<Category> emptyCategories;
    categoryService.setCategories(emptyCategories);
    globalState.setLoadedVaultPassword(password);
    log_e("[Vault] load done: count=%u heap=%u max=%u",
          (unsigned int)EntryStore::getInstance().count(),
          (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());

    if (isLegacyV1) {
        if (confirmationSelector.select(I18n::tr("Legacy Vault (v1)"), I18n::tr("Upgrade to AES-256-GCM?"))) {
            display.subMessage(I18n::tr("Upgrading to v2..."), 0);
            if (handleVaultSave()) {
                display.subMessage(I18n::tr("Upgraded to AES-256-GCM!"), 1800);
            }
        }
    }

    return true;
}

bool VaultController::loadNvsVault() {
    // Release any previously loaded vault entries/categories before loading from NVS
    {
        std::vector<Entry> emptyEntries;
        entryService.setEntries(emptyEntries);
        std::vector<Category> emptyCategories;
        categoryService.setCategories(emptyCategories);
    }

    display.topBar(I18n::tr("NVS Vault"), false, false);
    auto vaultBinary = nvsService.getBytes(globalState.getNvsVaultData());
    if (vaultBinary.empty()) {
        display.subMessage(I18n::tr("No vault in NVS"), 2000);
        return false;
    }

    auto password = stringPromptSelector.select(I18n::tr("Open encrypted vault"), I18n::tr("Enter master password"), "", false, true, false);
    if (password.empty()) {
        return false;
    }
    display.subMessage(I18n::tr("Loading..."), 0);

    auto vaultName = nvsService.getString(globalState.getNvsVaultName(), "NVS Vault");
    globalState.setLoadedVaultPath("NVS");
    globalState.setLoadedVaultIsNvs(true);
    bool loaded = loadVaultFromBinary(vaultBinary, vaultName, password);
    if (!password.empty()) {
        CryptoService::secureZero(&password[0], password.size());
        password.clear();
    }
    if (!loaded) {
        globalState.setLoadedVaultPath("");
        globalState.setLoadedVaultIsNvs(false);
        display.subMessage(I18n::tr("Invalid Password"), 2000);
        return false;
    }

    return true;
}

bool VaultController::loadDataFromEncryptedFile(std::string path) {
    // Release any previously loaded vault entries/categories before reading from SD
    {
        std::vector<Entry> emptyEntries;
        entryService.setEntries(emptyEntries);
        std::vector<Category> emptyCategories;
        categoryService.setCategories(emptyCategories);
    }

    auto vaultBinary = sdService.readBinaryFile(path);
    
    auto password = stringPromptSelector.select(I18n::tr("Open encrypted vault"), I18n::tr("Enter master password"), "", false, true, false);
    display.subMessage(I18n::tr("Loading..."), 0);

    auto vaultName = sdService.getFileName(path);
    bool loaded = loadVaultFromBinary(vaultBinary, vaultName, password);
    if (!password.empty()) {
        CryptoService::secureZero(&password[0], password.size());
        password.clear();
    }
    if (!loaded) {
        return false;
    }

    globalState.setLoadedVaultPath(path);
    globalState.setLoadedVaultIsNvs(false);

    auto parentDir = sdService.getParentDirectory(path);
    nvsService.saveString(globalState.getNvsLastUsedVaultPath(), parentDir);

    // Ask user whether to save the encrypted vault into NVS for SD-free usage
    if (confirmationSelector.select(I18n::tr("Save to NVS"), I18n::tr("Save vault to NVS?"))) {
        display.subMessage(I18n::tr("Saving..."), 0);
        try {
            auto rawBinary = sdService.readBinaryFile(path);
            log_e("[Vault] Save to NVS: read %uB from %s heap=%u max=%u",
                  (unsigned int)rawBinary.size(), path.c_str(),
                  (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
            if (!rawBinary.empty() && nvsService.saveBytes(globalState.getNvsVaultData(), rawBinary)) {
                nvsService.saveString(globalState.getNvsVaultName(), vaultName);
                display.subMessage(I18n::tr("Saved to NVS"), 1500);
            } else {
                display.subMessage(I18n::tr("NVS space full"), 2000);
            }
        } catch (const std::bad_alloc&) {
            log_e("[Vault] Save to NVS: bad_alloc heap=%u max=%u",
                  (unsigned int)ESP.getFreeHeap(), (unsigned int)ESP.getMaxAllocHeap());
            display.subMessage(I18n::tr("Out of memory"), 2000);
        }
    }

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
            if (CryptoService::isVaultV2(oldVaultBinary)) {
                std::string oldDecrypted;
                isValid = cryptoService.decryptVaultV2(oldVaultBinary, verifyPassword, oldDecrypted);
                oldVaultBinary.clear();
                oldVaultBinary.shrink_to_fit();
                if (!oldDecrypted.empty()) {
                    CryptoService::secureZero(&oldDecrypted[0], oldDecrypted.size());
                    oldDecrypted.clear();
                    oldDecrypted.shrink_to_fit();
                }
            } else {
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

                    try {
                        auto oldDecrypted = cryptoService.decryptWithPassphrase(oldEncrypted, verifyPassword, oldSalt);
                        oldEncrypted.clear(); oldEncrypted.shrink_to_fit();
                        oldSalt.clear(); oldSalt.shrink_to_fit();

                        if (!oldDecrypted.empty()) {
                            auto calcChecksum = cryptoService.generateChecksum(oldDecrypted, globalState.getChecksumSize());
                            CryptoService::secureZero(&oldDecrypted[0], oldDecrypted.size());
                            oldDecrypted.clear(); oldDecrypted.shrink_to_fit();
                            isValid = (calcChecksum == oldChecksum);
                        }
                    } catch (...) {
                    }
                }
            }
        }

        if (!verifyPassword.empty()) {
            CryptoService::secureZero(&verifyPassword[0], verifyPassword.size());
            verifyPassword.clear();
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
    if (!csvContent.empty()) {
        CryptoService::secureZero(&csvContent[0], csvContent.size());
    }
    csvContent.clear();
    csvContent.shrink_to_fit();

    if (importedEntries.empty()) {
        Serial.println("[Import CSV] ERROR: No valid entries parsed from CSV!");
        sdService.close();
        display.subMessage(I18n::tr("No valid entries"), 2000);
        return false;
    }

    constexpr size_t MIN_MASTER_PASSWORD_LEN = 8;
    std::string pass1 = "";
    std::string pass2 = "";
    do {
        if (!pass1.empty()) CryptoService::secureZero(&pass1[0], pass1.size());
        if (!pass2.empty()) CryptoService::secureZero(&pass2[0], pass2.size());
        pass1 = stringPromptSelector.select(I18n::tr("New Vault Password"), I18n::tr("Enter master pwd (8+)"), "", false, true, false, MIN_MASTER_PASSWORD_LEN);
        pass2 = stringPromptSelector.select(I18n::tr("Repeat Password"), I18n::tr("Repeat master pwd (8+)"), "", false, true, false, MIN_MASTER_PASSWORD_LEN);
        if (pass1 != pass2) { display.subMessage(I18n::tr("Do not match"), 2000); }
    } while (pass1 != pass2);
    if (!pass2.empty()) {
        CryptoService::secureZero(&pass2[0], pass2.size());
        pass2.clear();
    }

    display.subMessage(I18n::tr("Encrypting Vault..."), 0);

    // Save entries to entryService FIRST, before we modify/clear importedEntries in serialization
    entryService.setEntries(importedEntries);
    entryService.setContainerName(vaultName);
    std::vector<Category> emptyCategories;
    categoryService.setCategories(emptyCategories);

    auto jsonData = jsonTransformer.mergeEntriesAndCategoriesToJson(importedEntries, emptyCategories);

    std::vector<uint8_t> finalData;
    bool ok = cryptoService.encryptVaultV2(jsonData, pass1, finalData);

    // Zeroize and release unencrypted json string memory
    CryptoService::secureZero(&jsonData[0], jsonData.size());
    jsonData.clear();
    jsonData.shrink_to_fit();

    if (!ok) {
        if (!pass1.empty()) CryptoService::secureZero(&pass1[0], pass1.size());
        display.subMessage("Encrypt failed", 2000);
        return false;
    }

    if (!sdService.getSdState()) {
        sdService.begin();
    }
    auto defaultVaultFolder = globalState.getDefaultVaultPath();
    sdService.ensureDirectory(defaultVaultFolder);
    bool writeOk = sdService.writeBinaryFile(vaultPath, finalData);
    sdService.close();

    if (!writeOk) {
        if (!pass1.empty()) CryptoService::secureZero(&pass1[0], pass1.size());
        display.subMessage(I18n::tr("Failed to save vault"), 2000);
        return false;
    }

    sdService.removeCachedPath(globalState.getDefaultVaultPath());
    globalState.setLoadedVaultPassword(pass1);
    if (!pass1.empty()) {
        CryptoService::secureZero(&pass1[0], pass1.size());
        pass1.clear();
    }
    globalState.setLoadedVaultPath(vaultPath);
    globalState.setLoadedVaultIsNvs(false);

    auto parentDir = sdService.getParentDirectory(vaultPath);
    nvsService.saveString(globalState.getNvsLastUsedVaultPath(), parentDir);

    display.topBar(vaultName, false, false);
    display.subMessage(I18n::tr("CSV Imported!"), 1200);
    if (confirmationSelector.select(I18n::tr("Secure Delete CSV"), I18n::tr("Wipe & delete CSV on SD?"))) {
        if (sdService.begin()) {
            bool wiped = sdService.secureDeleteFile(selectedCsvPath);
            sdService.removeCachedPath(sdService.getParentDirectory(selectedCsvPath));
            sdService.close();
            if (wiped) {
                display.subMessage(I18n::tr("CSV securely wiped!"), 1800);
            } else {
                display.subMessage(I18n::tr("Delete plaintext CSV on SD!"), 2500);
            }
        } else {
            display.subMessage(I18n::tr("Delete plaintext CSV on SD!"), 2500);
        }
    } else {
        display.subMessage(I18n::tr("Delete plaintext CSV on SD!"), 2500);
    }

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