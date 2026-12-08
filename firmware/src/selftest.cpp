#include "selftest.h"

#include <Arduino.h>

namespace selftest {

namespace {

void show(uint32_t stepMillis, const char* label) {
    FastLED.show();
    Serial.printf("[selftest] %s\n", label);
    delay(stepMillis);
}

}  // namespace

void run(CRGB* leds, int count, uint32_t stepMillis, uint8_t brightness) {
    const uint8_t previous = FastLED.getBrightness();
    FastLED.setBrightness(brightness);

    const struct {
        CRGB colour;
        const char* label;
    } fills[] = {
        {CRGB::Red, "alle rot"},
        {CRGB::Green, "alle gruen"},
        {CRGB::Blue, "alle blau"},
        {CRGB(255, 160, 60), "alle warmweiss"},
    };
    for (const auto& f : fills) {
        fill_solid(leds, count, f.colour);
        show(stepMillis, f.label);
    }

    char label[24];
    for (int i = 0; i < count; i++) {
        fill_solid(leds, count, CRGB::Black);
        leds[i] = CRGB(255, 120, 0);
        snprintf(label, sizeof label, "nur Kerze %d", i + 1);
        show(stepMillis, label);
    }

    FastLED.clear(true);
    FastLED.setBrightness(previous);
}

}  // namespace selftest
