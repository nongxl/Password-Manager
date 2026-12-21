#ifndef UNIT_TEST

#include <M5Cardputer.h>
#include <Views/CardputerView.h>
#include <Inputs/CardputerInput.h>
#include <Providers/DependencyProvider.h>
#include <Dispatchers/ActionDispatcher.h>

using namespace views;
using namespace inputs;

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println("\n[SYSTEM] M5Cardputer Password Manager Started.");

    auto cfg = M5.config();
    M5Cardputer.begin(cfg, true);

    static CardputerView display;
    static CardputerInput input;

    static DependencyProvider provider(display, input);
    provider.setup();

    static ActionDispatcher dispatcher(provider);
    dispatcher.setup();
    try {
        dispatcher.run();
    } catch (const std::exception& e) {
        Serial.printf("[FATAL] Uncaught exception: %s\n", e.what());
        display.topBar("FATAL ERROR", false, false);
        display.subMessage(std::string(e.what()), 10000);
        while (true) { delay(1000); }
    } catch (...) {
        Serial.println("[FATAL] Uncaught unknown exception");
        display.topBar("FATAL ERROR", false, false);
        display.subMessage("Unknown exception", 10000);
        while (true) { delay(1000); }
    }
}

void loop() {
    // Empty as all logic is handled in dispatcher
}

#endif
