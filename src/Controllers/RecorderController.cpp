#include "RecorderController.h"
#include <M5Cardputer.h>
#include <Services/I18nService.h>
#include <Inputs/InputKeys.h>
#include <Views/ThemeStyle.h>
#include <Models/RecordingItem.h>
#include <vector>

RecorderController::RecorderController(IView& display,
                                       SdService& sdService,
                                       AudioRecorderService& audioService,
                                       ConfirmationSelector& confirmationSelector,
                                       InactivityManager& inactivityManager)
    : display(display),
      sdService(sdService),
      audioService(audioService),
      confirmationSelector(confirmationSelector),
      inactivityManager(inactivityManager) {}

void RecorderController::drainInput() {
    for (int i = 0; i < 6; ++i) {
        M5Cardputer.update();
        delay(10);
    }
}

RecorderController::RecKeyEvent RecorderController::pollKeyEvent() {
    M5Cardputer.update();

    static uint32_t lastG0Ms = 0;
    if (M5Cardputer.BtnA.wasPressed()) {
        uint32_t now = millis();
        if (now - lastG0Ms > 220) {
            lastG0Ms = now;
            return RecKeyEvent::BtnG0;
        }
    }

    if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
        Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();

        if (status.enter) return RecKeyEvent::Enter;
        if (status.del)   return RecKeyEvent::Del;

        for (auto c : status.word) {
            if (c == KEY_ESC_CUSTOM)  return RecKeyEvent::Esc;
            if (c == KEY_ARROW_UP)    return RecKeyEvent::Up;
            if (c == KEY_ARROW_DOWN)  return RecKeyEvent::Down;
            if (c == KEY_ARROW_LEFT)  return RecKeyEvent::Left;
            if (c == KEY_ARROW_RIGHT) return RecKeyEvent::Right;
            return RecKeyEvent::AnyOther;
        }

        if (status.space || status.tab) {
            return RecKeyEvent::AnyOther;
        }
    }

    return RecKeyEvent::None;
}

void RecorderController::handleRecorder() {
    display.topBar(I18n::tr("Recorder"), true, false, true);
    display.subMessage(I18n::tr("Loading..."), 250);

    if (!sdService.getSdState() && !sdService.begin()) {
        display.subMessage(I18n::tr("SD card not found"), 1500);
        return;
    }

    std::vector<RecordingItem> items;
    audioService.loadRecordings(items);

    size_t selectedIndex = 0;
    size_t activeIndex = 0;
    RecorderViewModel::State state = RecorderViewModel::State::Idle;

    uint32_t lastRenderMs = 0;
    uint32_t lastKeepAliveMs = millis();
    uint32_t lastDecayMs = 0;
    bool needsRender = true;
    bool exitRequested = false;

    drainInput();

    while (!exitRequested) {
        uint32_t now = millis();

        // Drive streaming audio tasks
        if (state == RecorderViewModel::State::Recording) {
            if (activeIndex < items.size()) {
                audioService.tickRecording(items[activeIndex]);
            }
        } else if (state == RecorderViewModel::State::Playing) {
            if (!audioService.tickPlayback()) {
                state = RecorderViewModel::State::Idle;
                needsRender = true;
            }
        } else if (state == RecorderViewModel::State::PlayPaused ||
                   state == RecorderViewModel::State::RecPaused) {
            if (now - lastDecayMs >= 60) {
                lastDecayMs = now;
                audioService.decayVisuals();
                needsRender = true;
            }
        }

        // Prevent screen dimming / vault lock while recording or playing
        if ((state == RecorderViewModel::State::Recording || state == RecorderViewModel::State::Playing) &&
            (now - lastKeepAliveMs >= 500)) {
            lastKeepAliveMs = now;
            inactivityManager.reset();
        }

        RecKeyEvent ev = pollKeyEvent();
        if (ev != RecKeyEvent::None) {
            inactivityManager.reset();
            needsRender = true;

            const bool inRec = (state == RecorderViewModel::State::Recording ||
                                state == RecorderViewModel::State::RecPaused);

            if (inRec) {
                if (ev == RecKeyEvent::Esc || ev == RecKeyEvent::BtnG0) {
                    // Save and return to list with cursor focused on the new recording
                    audioService.finishRecording(items, activeIndex, true);
                    state = RecorderViewModel::State::Idle;
                    selectedIndex = (activeIndex < items.size()) ? activeIndex : 0;
                    display.setAudioStatusIcon(static_cast<uint8_t>(views::AudioStatusIcon::None), true);
                    display.subMessage(I18n::tr("Recording saved"), 500);
                    drainInput();
                } else if (ev == RecKeyEvent::Del) {
                    if (state == RecorderViewModel::State::Recording) {
                        audioService.pauseRecording();
                        state = RecorderViewModel::State::RecPaused;
                    }
                    bool confirmed = confirmationSelector.select(
                        I18n::tr("Delete recording"),
                        I18n::tr("Delete this audio?"));
                    drainInput();
                    if (confirmed) {
                        audioService.finishRecording(items, activeIndex, false);
                        state = RecorderViewModel::State::Idle;
                        if (selectedIndex >= items.size() && !items.empty()) {
                            selectedIndex = items.size() - 1;
                        } else if (items.empty()) {
                            selectedIndex = 0;
                        }
                        display.setAudioStatusIcon(static_cast<uint8_t>(views::AudioStatusIcon::None), true);
                        display.subMessage(I18n::tr("Recording deleted"), 500);
                    }
                } else {
                    // Any other key toggles pause / resume (appends to the same WAV file)
                    if (state == RecorderViewModel::State::Recording) {
                        audioService.pauseRecording();
                        state = RecorderViewModel::State::RecPaused;
                    } else {
                        if (audioService.resumeRecording()) {
                            state = RecorderViewModel::State::Recording;
                        } else {
                            display.subMessage(I18n::tr("Rec failed"), 800);
                        }
                    }
                }
            } else {
                // Idle / Playing / PlayPaused
                if (ev == RecKeyEvent::BtnG0) {
                    if (state == RecorderViewModel::State::Playing ||
                        state == RecorderViewModel::State::PlayPaused) {
                        audioService.stopPlayback();
                        state = RecorderViewModel::State::Idle;
                    }
                    size_t newIdx = 0;
                    if (audioService.startRecording(items, newIdx)) {
                        activeIndex = newIdx;
                        selectedIndex = newIdx;
                        state = RecorderViewModel::State::Recording;
                    } else {
                        display.subMessage(I18n::tr("Rec failed"), 1000);
                    }
                } else if (ev == RecKeyEvent::Esc) {
                    if (state == RecorderViewModel::State::Playing ||
                        state == RecorderViewModel::State::PlayPaused) {
                        audioService.stopPlayback();
                        state = RecorderViewModel::State::Idle;
                    }
                    exitRequested = true;
                } else if (ev == RecKeyEvent::Up && !items.empty()) {
                    if (state == RecorderViewModel::State::Playing ||
                        state == RecorderViewModel::State::PlayPaused) {
                        audioService.stopPlayback();
                        state = RecorderViewModel::State::Idle;
                    }
                    if (selectedIndex == 0) selectedIndex = items.size() - 1;
                    else selectedIndex--;
                } else if (ev == RecKeyEvent::Down && !items.empty()) {
                    if (state == RecorderViewModel::State::Playing ||
                        state == RecorderViewModel::State::PlayPaused) {
                        audioService.stopPlayback();
                        state = RecorderViewModel::State::Idle;
                    }
                    selectedIndex = (selectedIndex + 1) % items.size();
                } else if (ev == RecKeyEvent::Enter && !items.empty()) {
                    if (state == RecorderViewModel::State::Idle) {
                        if (audioService.startPlayback(items[selectedIndex])) {
                            activeIndex = selectedIndex;
                            state = RecorderViewModel::State::Playing;
                        } else {
                            display.subMessage(I18n::tr("Play failed"), 1000);
                        }
                    } else if (state == RecorderViewModel::State::Playing) {
                        audioService.pausePlayback();
                        state = RecorderViewModel::State::PlayPaused;
                    } else if (state == RecorderViewModel::State::PlayPaused) {
                        audioService.resumePlayback();
                        state = RecorderViewModel::State::Playing;
                    }
                } else if (ev == RecKeyEvent::Left &&
                           (state == RecorderViewModel::State::Playing ||
                            state == RecorderViewModel::State::PlayPaused)) {
                    audioService.seekRelative(-5000);
                } else if (ev == RecKeyEvent::Right &&
                           (state == RecorderViewModel::State::Playing ||
                            state == RecorderViewModel::State::PlayPaused)) {
                    audioService.seekRelative(5000);
                } else if (ev == RecKeyEvent::Del && !items.empty()) {
                    if (state == RecorderViewModel::State::Playing ||
                        state == RecorderViewModel::State::PlayPaused) {
                        audioService.stopPlayback();
                        state = RecorderViewModel::State::Idle;
                    }
                    bool confirmed = confirmationSelector.select(
                        I18n::tr("Delete recording"),
                        I18n::tr("Delete this audio?"));
                    drainInput();
                    if (confirmed) {
                        audioService.deleteRecording(items, selectedIndex);
                        if (selectedIndex >= items.size() && !items.empty()) {
                            selectedIndex = items.size() - 1;
                        } else if (items.empty()) {
                            selectedIndex = 0;
                        }
                        display.subMessage(I18n::tr("Recording deleted"), 500);
                    }
                }
            }
        }

        // Throttle screen refresh (~30 FPS during active audio, on-demand when idle)
        bool activeVis = (state == RecorderViewModel::State::Recording ||
                          state == RecorderViewModel::State::Playing);
        if (!exitRequested && (needsRender || (activeVis && (now - lastRenderMs >= 33)))) {
            lastRenderMs = now;
            needsRender = false;
            bool blinkOn = ((now / 450) % 2) == 0;

            views::AudioStatusIcon icon = views::AudioStatusIcon::None;
            switch (state) {
                case RecorderViewModel::State::Recording:  icon = views::AudioStatusIcon::Recording; break;
                case RecorderViewModel::State::RecPaused:  icon = views::AudioStatusIcon::RecPaused; break;
                case RecorderViewModel::State::Playing:    icon = views::AudioStatusIcon::Playing; break;
                case RecorderViewModel::State::PlayPaused: icon = views::AudioStatusIcon::PlayPaused; break;
                default:                                   icon = views::AudioStatusIcon::None; break;
            }
            display.setAudioStatusIcon(static_cast<uint8_t>(icon), blinkOn);

            RecorderViewModel vm;
            vm.items = &items;
            vm.selectedIndex = selectedIndex;
            vm.activeIndex = activeIndex;
            vm.state = state;
            if (state == RecorderViewModel::State::Recording ||
                state == RecorderViewModel::State::RecPaused) {
                vm.currentMs = audioService.getRecordedMs();
                vm.totalMs = vm.currentMs;
            } else if (state == RecorderViewModel::State::Playing ||
                       state == RecorderViewModel::State::PlayPaused) {
                vm.currentMs = audioService.getPlaybackPositionMs();
                vm.totalMs = audioService.getPlaybackDurationMs();
            }
            vm.vuLevel = audioService.getVuLevel();
            vm.wavePoints = audioService.getWavePoints();
            vm.wavePointCount = AudioRecorderService::kWavePointCount;
            vm.spectrumBands = audioService.getSpectrumBands();
            vm.spectrumPeaks = audioService.getSpectrumPeaks();
            vm.spectrumCount = AudioRecorderService::kSpectrumBandCount;
            vm.overviewWave = audioService.getOverviewWave();
            vm.overviewCount = AudioRecorderService::kOverviewPointCount;
            vm.blinkOn = blinkOn;

            display.drawRecorderScreen(vm);
        }

        if (state == RecorderViewModel::State::Recording ||
            state == RecorderViewModel::State::Playing) {
            delay(1);
        } else {
            delay(8);
        }
    }

    display.setAudioStatusIcon(static_cast<uint8_t>(views::AudioStatusIcon::None), true);
    audioService.shutdown();
}
