#pragma once

#include <FastLED.h>

// LED test pattern: all candles red, green, blue, warm white, then each candle on its own in orange.
// A missing colour points at one LED or its solder joint, a dark candle from some point on at the data line
// between that candle and the one before. Blocks for 8 * stepMillis and logs each step to the serial port.
namespace selftest {

void run(CRGB* leds, int count, uint32_t stepMillis, uint8_t brightness = 40);

}  // namespace selftest
