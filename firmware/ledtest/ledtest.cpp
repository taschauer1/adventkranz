// Solder test for the LED chain: plays the same pattern as the self test of the wreath firmware, in an
// endless loop with one second per step. No WiFi needed.
//   pio run -e ledtest -t upload, then pio device monitor
// The blue LED on the SuperMini (GPIO 8) toggles with every round (8 s), so you can see the firmware running.

#include <Arduino.h>
#include <FastLED.h>

#if __has_include("config.h")
#include "config.h"
#else
#include "config.example.h"
#endif

#include "selftest.h"

namespace {
constexpr int kCandles = 4;
constexpr int kStatusLedPin = 8;
CRGB leds[kCandles];
bool statusOn = false;
}  // namespace

void setup() {
    Serial.begin(115200);
    pinMode(kStatusLedPin, OUTPUT);
    FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, kCandles);
    FastLED.clear(true);
    delay(500);
    Serial.println("[ledtest] start");
}

void loop() {
    statusOn = !statusOn;
    digitalWrite(kStatusLedPin, statusOn ? LOW : HIGH);
    selftest::run(leds, kCandles, 1000);
}
