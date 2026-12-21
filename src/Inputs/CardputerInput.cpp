#include "CardputerInput.h"
#include "Animations/LiltAnim.h"

namespace inputs {


char CardputerInput::handler() {

    // Update keyboard state
    M5Cardputer.update();

    // Bouton GO
    if (M5Cardputer.BtnA.isPressed()) {
        delay(150); // debounce
        return KEY_ESC_CUSTOM;
    }
    
    static char heldKey = KEY_NONE;
    static unsigned long pressStartMs = 0;
    static unsigned long lastRepeatMs = 0;
    static unsigned long repeatIntervalMs = 110;
    constexpr unsigned long REPEAT_DELAY_MS = 320;
    constexpr unsigned long REPEAT_INTERVAL_INIT_MS = 110;
    constexpr unsigned long REPEAT_INTERVAL_MIN_MS = 45;
    constexpr unsigned long REPEAT_ACCEL_STEP_MS = 12;

    if (M5Cardputer.Keyboard.isChange()) {

        if (M5Cardputer.Keyboard.isPressed()) {
            Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();
            Serial.printf("[Input] Pressed count: %d, ctrl: %d, fn: %d, shift: %d, word_empty: %d\n", 
                          (int)M5Cardputer.Keyboard.keyList().size(), status.ctrl, status.fn, status.shift, status.word.empty());

            if (status.enter) { // go to next menu
                heldKey = KEY_NONE;
                return KEY_OK;
            }
            if (status.ctrl && status.word.empty() && !status.del && !status.enter && !status.space && !status.tab) {
                static unsigned long lastImeToggle = 0;
                if (millis() - lastImeToggle > 350) { 
                    lastImeToggle = millis();
                    heldKey = KEY_NONE;
                    Serial.println("[Input] Triggering KEY_IME_TOGGLE!");
                    return KEY_IME_TOGGLE;
                }
            }
            if (status.del) { 
                heldKey = KEY_NONE;
                return KEY_DEL;
            }
            
            if(M5Cardputer.Keyboard.isKeyPressed(KEY_ARROW_LEFT)) { // go back to previous menu
                heldKey = KEY_NONE;
                return KEY_ARROW_LEFT;
            }

            if(M5Cardputer.Keyboard.isKeyPressed(KEY_ARROW_RIGHT)) { // go to next menu
                heldKey = KEY_NONE;
                return KEY_ARROW_RIGHT;
            }

            for (auto c : status.word) {
                // Issue with %, the only key that requires 2 inputs to display
                if (c == '%') {
                    heldKey = KEY_NONE;
                    return '5'; 
                }
                if (c == KEY_ARROW_UP || c == KEY_ARROW_DOWN) {
                    heldKey = c;
                    pressStartMs = millis();
                    lastRepeatMs = pressStartMs;
                    repeatIntervalMs = REPEAT_INTERVAL_INIT_MS;
                } else {
                    heldKey = KEY_NONE;
                }
                return c; // retourner le premier char saisi
            }
        } else {
            heldKey = KEY_NONE;
        }
    } else if (heldKey == KEY_ARROW_UP || heldKey == KEY_ARROW_DOWN) {
        if (M5Cardputer.Keyboard.isPressed()) {
            unsigned long now = millis();
            if (now - pressStartMs >= REPEAT_DELAY_MS && now - lastRepeatMs >= repeatIntervalMs) {
                lastRepeatMs = now;
                if (repeatIntervalMs > REPEAT_INTERVAL_MIN_MS + REPEAT_ACCEL_STEP_MS) {
                    repeatIntervalMs -= REPEAT_ACCEL_STEP_MS;
                } else {
                    repeatIntervalMs = REPEAT_INTERVAL_MIN_MS;
                }
                return heldKey;
            }
        } else {
            heldKey = KEY_NONE;
        }
    }
    delay(lilt::Scheduler::busy() ? 2 : 10); // adaptive polling for smooth 60FPS animations
    return KEY_NONE;
}

void CardputerInput::waitPress() {
  while(1){
    M5Cardputer.update();
    if (M5Cardputer.Keyboard.isChange()) {
      if (M5Cardputer.Keyboard.isPressed()) {
        Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();
        return;
      }
    }
    delay(10);
  }
}

}