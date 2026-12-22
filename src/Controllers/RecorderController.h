#ifndef RECORDER_CONTROLLER_H
#define RECORDER_CONTROLLER_H

#include "Views/IView.h"
#include "Services/SdService.h"
#include "Services/AudioRecorderService.h"
#include "Selectors/ConfirmationSelector.h"
#include "Managers/InactivityManager.h"

class RecorderController {
public:
    RecorderController(IView& display,
                       SdService& sdService,
                       AudioRecorderService& audioService,
                       ConfirmationSelector& confirmationSelector,
                       InactivityManager& inactivityManager);

    void handleRecorder();

private:
    enum class RecKeyEvent : uint8_t {
        None = 0,
        BtnG0,
        Esc,
        Enter,
        Del,
        Up,
        Down,
        Left,
        Right,
        AnyOther
    };

    RecKeyEvent pollKeyEvent();
    void drainInput();

    IView& display;
    SdService& sdService;
    AudioRecorderService& audioService;
    ConfirmationSelector& confirmationSelector;
    InactivityManager& inactivityManager;
};

#endif // RECORDER_CONTROLLER_H
