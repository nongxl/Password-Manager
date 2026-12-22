#ifndef DEPENDENCY_PROVIDER_H
#define DEPENDENCY_PROVIDER_H

#include "Views/IView.h"
#include "Inputs/IInput.h"
#include "Services/CryptoService.h"
#include "Services/EntryService.h"
#include "Services/CategoryService.h"
#include "Services/SdService.h"
#include "Services/NvsService.h"
#include "Services/UsbService.h"
#include "Services/LedService.h"
#include "Services/AudioRecorderService.h"
#include "Transformers/JsonTransformer.h"
#include "Transformers/ModelTransformer.h"
#include "Transformers/TimeTransformer.h"
#include "Selectors/VerticalSelector.h"
#include "Selectors/HorizontalSelector.h"
#include "Selectors/FieldEditorSelector.h"
#include "Selectors/StringPromptSelector.h"
#include "Selectors/ConfirmationSelector.h"
#include "Selectors/FieldActionSelector.h"
#include "Repositories/EntryRepository.h"
#include "Repositories/CategoryRepository.h"
#include "Controllers/VaultController.h"
#include "Controllers/EntryController.h"
#include "Controllers/UtilityController.h"
#include "Controllers/RecorderController.h"
#include "Managers/InactivityManager.h"

class DependencyProvider {
public:
    DependencyProvider(IView& view, IInput& input);
    void setup();

    // Accessors for core components
    IView& getView();
    IInput& getInput();

    // Repositories
    EntryRepository& getEntryRepository();
    CategoryRepository& getCategoryRepository();

    // Services
    CryptoService& getCryptoService();
    EntryService& getEntryService();
    CategoryService& getCategoryService();
    SdService& getSdService();
    NvsService& getNvsService();
    UsbService& getUsbService();
    LedService& getLedService();
    AudioRecorderService& getAudioRecorderService();

    // Transformers
    JsonTransformer& getJsonTransformer();
    ModelTransformer& getModelTransformer();
    TimeTransformer& getTimeTransformer();

    // Selectors
    VerticalSelector& getVerticalSelector();
    HorizontalSelector& getHorizontalSelector();
    FieldEditorSelector& getFieldEditorSelector();
    FieldActionSelector& getFieldActionSelector();
    StringPromptSelector& getStringPromptSelector();
    ConfirmationSelector& getConfirmationSelector();

    // Controllers
    VaultController& getVaultController();
    EntryController& getEntryController();
    UtilityController& getUtilityController();
    RecorderController& getRecorderController();

    // Managers
    InactivityManager& getInactivityManager();

private:
    IView& view;
    IInput& input;

    // Repositories
    EntryRepository entryRepository;
    CategoryRepository categoryRepository;

    // Services
    CryptoService cryptoService;
    EntryService entryService;
    CategoryService categoryService;
    SdService sdService;
    NvsService nvsService;
    UsbService usbService;
    LedService ledService;
    AudioRecorderService audioRecorderService;

    // Transformers
    JsonTransformer jsonTransformer;
    ModelTransformer modelTransformer;
    TimeTransformer timeTransformer;

    // Selectors
    VerticalSelector verticalSelector;
    HorizontalSelector horizontalSelector;
    FieldEditorSelector fieldEditorSelector;
    FieldActionSelector fieldActionSelector;
    StringPromptSelector stringPromptSelector;
    ConfirmationSelector confirmationSelector;

    // Controllers
    VaultController vaultController;
    EntryController entryController;
    UtilityController utilityController;
    RecorderController recorderController;

    // Managers
    InactivityManager inactivityManager;

};

#endif // DEPENDENCY_PROVIDER_H
