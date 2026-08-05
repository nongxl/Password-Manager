#include "CardputerInput.h"

namespace inputs {


char CardputerInput::handler() {

    // Update keyboard state
    M5Cardputer.update();

    // Bouton GO
    if (M5Cardputer.BtnA.isPressed()) {
        delay(150); // debounce
        return KEY_ESC_CUSTOM;
    }
    
    if (M5Cardputer.Keyboard.isChange()) {

        if (M5Cardputer.Keyboard.isPressed()) {
            Keyboard_Class::KeysState status = M5Cardputer.Keyboard.keysState();
            Serial.printf("[Input] Pressed count: %d, ctrl: %d, fn: %d, shift: %d, word_empty: %d\n", 
                          (int)M5Cardputer.Keyboard.keyList().size(), status.ctrl, status.fn, status.shift, status.word.empty());

            if (status.enter) { // go to next menu
                return KEY_OK;
            }
            if (status.ctrl && status.word.empty() && !status.del && !status.enter && !status.space && !status.tab) {
                static unsigned long lastImeToggle = 0;
                if (millis() - lastImeToggle > 350) { 
                    lastImeToggle = millis();
                    Serial.println("[Input] Triggering KEY_IME_TOGGLE!");
                    return KEY_IME_TOGGLE;
                }
            }
            if (status.del) { 
                return KEY_DEL;
            }
            
            if(M5Cardputer.Keyboard.isKeyPressed(KEY_ARROW_LEFT)) { // go back to previous menu
                return KEY_ARROW_LEFT;
            }

            if(M5Cardputer.Keyboard.isKeyPressed(KEY_ARROW_RIGHT)) { // go to next menu
                return KEY_ARROW_RIGHT;
            }

            for (auto c : status.word) {
                // Issue with %, the only key that requires 2 inputs to display
                if (c == '%') {
                    return '5'; 
                }
                return c; // retourner le premier char saisi
            }
        }
    }
    delay(10); // debounce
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