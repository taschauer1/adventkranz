#pragma once

#include <cstdint>

// Morse code for the effect "Morse". Pure functions so the timing can be unit tested natively.
namespace morse {

// Dots and dashes for a character (".-" for A), nullptr for characters without a code. Expects upper case.
const char* code(char c);

// Whether the signal is on at this time. The text repeats with a long pause; unknown characters are skipped,
// a space is a word gap. Timing as in the standard: dot 1 unit, dash 3, gap in a letter 1, between letters 3,
// between words 7, before the repeat 14. Always false for an empty text.
bool signal(const char* text, uint32_t millis, uint32_t unitMillis);

}  // namespace morse
