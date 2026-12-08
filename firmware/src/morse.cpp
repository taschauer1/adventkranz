#include "morse.h"

namespace morse {

namespace {

constexpr uint32_t kRepeatGap = 14;

const char* const kLetters[26] = {
    ".-",   "-...", "-.-.", "-..",  ".",    "..-.", "--.",  "....", "..",   ".---", "-.-",  ".-..", "--",
    "-.",   "---",  ".--.", "--.-", ".-.",  "...",  "-",    "..-",  "...-", ".--",  "-..-", "-.--", "--..",
};
const char* const kDigits[10] = {"-----", ".----", "..---", "...--", "....-",
                                 ".....", "-....", "--...", "---..", "----."};

// Walks the text as on/off segments (in units) and calls visit(on, units) for each; stops when it returns false.
template <typename Visit>
void walk(const char* text, Visit visit) {
    bool pendingLetterGap = false;
    bool pendingWordGap = false;
    for (const char* p = text; *p != '\0'; p++) {
        if (*p == ' ') {
            if (pendingLetterGap) pendingWordGap = true;  // a space only counts after a letter
            continue;
        }
        const char* dots = code(*p);
        if (dots == nullptr) continue;
        if (pendingWordGap) {
            if (!visit(false, 7)) return;
        } else if (pendingLetterGap) {
            if (!visit(false, 3)) return;
        }
        for (const char* d = dots; *d != '\0'; d++) {
            if (d != dots && !visit(false, 1)) return;
            if (!visit(true, *d == '-' ? 3 : 1)) return;
        }
        pendingLetterGap = true;
        pendingWordGap = false;
    }
    if (pendingLetterGap) visit(false, kRepeatGap);
}

}  // namespace

const char* code(char c) {
    if (c >= 'A' && c <= 'Z') return kLetters[c - 'A'];
    if (c >= '0' && c <= '9') return kDigits[c - '0'];
    switch (c) {
        case '.': return ".-.-.-";
        case ',': return "--..--";
        case '?': return "..--..";
        case '/': return "-..-.";
        case '-': return "-....-";
        default: return nullptr;
    }
}

bool signal(const char* text, uint32_t millis, uint32_t unitMillis) {
    if (text == nullptr || unitMillis == 0) return false;
    uint32_t total = 0;
    walk(text, [&](bool, uint32_t units) {
        total += units;
        return true;
    });
    if (total == 0) return false;

    uint32_t position = (millis / unitMillis) % total;
    bool on = false;
    walk(text, [&](bool segmentOn, uint32_t units) {
        if (position < units) {
            on = segmentOn;
            return false;
        }
        position -= units;
        return true;
    });
    return on;
}

}  // namespace morse
