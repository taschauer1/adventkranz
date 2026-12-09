#include "control.h"

#include <ArduinoJson.h>

#include <cstring>

namespace control {

namespace {

bool burnsAutomatically(int candle, int adventCount) { return candle < adventCount; }

void takeOverCurrentPicture(State& state, int adventCount) {
    for (int i = 0; i < kCandles; i++) state.manual[i] = state.power && burnsAutomatically(i, adventCount);
    state.automatic = false;
}

bool equalsIgnoringCase(const char* a, unsigned length, const char* b) {
    if (std::strlen(b) != length) return false;
    for (unsigned i = 0; i < length; i++) {
        char c = a[i];
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        if (c != b[i]) return false;
    }
    return true;
}

}  // namespace

bool shouldBurn(const State& state, int candle, int adventCount) {
    if (!state.power || candle < 0 || candle >= kCandles) return false;
    return state.automatic ? burnsAutomatically(candle, adventCount) : state.manual[candle];
}

bool isShining(const State& state, int adventCount, bool officeTime) {
    if (!state.power) return false;
    if (state.officeHours && !officeTime) return false;
    if (usesAllCandles(state.effect) || state.effect == Effect::ShootingStar) return true;
    int burning = 0;
    for (int i = 0; i < kCandles; i++) {
        if (shouldBurn(state, i, adventCount)) burning++;
    }
    if (state.blownOut) burning--;  // the newest burning candle is out and only smokes
    return burning > 0;
}

bool setPower(State& state, bool on) {
    if (state.power == on) return false;
    state.power = on;
    return true;
}

bool setBrightness(State& state, uint8_t brightness) {
    if (state.brightness == brightness) return false;
    state.brightness = brightness;
    return true;
}

bool setAutomatic(State& state, bool on, int adventCount) {
    if (state.automatic == on) return false;
    if (on) {
        state.automatic = true;
    } else {
        // Keep the candles that burn now; with the wreath off, keep the last manual selection.
        if (state.power) takeOverCurrentPicture(state, adventCount);
        else state.automatic = false;
    }
    return true;
}

bool setOfficeHours(State& state, bool on) {
    if (state.officeHours == on) return false;
    state.officeHours = on;
    return true;
}

const char* effectName(Effect effect) {
    switch (effect) {
        case Effect::Restless: return "Unruhig";
        case Effect::Choke: return "Ersticken";
        case Effect::Disco: return "Disco";
        case Effect::Heartbeat: return "Herzschlag";
        case Effect::Emergency: return "Einsatz";
        case Effect::Morse: return "Morse";
        case Effect::Campfire: return "Lagerfeuer";
        case Effect::TrafficLight: return "Ampel";
        case Effect::Fireflies: return "Glühwürmchen";
        case Effect::Beacon: return "Drehspiegel";
        case Effect::Strobe: return "Blitzer";
        case Effect::RedBlue: return "Rot-Blau";
        case Effect::Christmas: return "Christbaum";
        case Effect::Thunderstorm: return "Gewitter";
        case Effect::Chaser: return "Lauflicht";
        case Effect::Sunrise: return "Sonnenaufgang";
        case Effect::Matrix: return "Matrix";
        case Effect::Breathe: return "Atmen";
        case Effect::Fireworks: return "Feuerwerk";
        case Effect::ShootingStar: return "Sternschnuppe";
        case Effect::Neon: return "Neonröhre";
        case Effect::LooseContact: return "Wackelkontakt";
        case Effect::Pager: return "Alarmierung";
        case Effect::RedCross: return "Rotes Kreuz";
        case Effect::PassBy: return "Vorbeifahrt";
        case Effect::Pong: return "Pong";
        case Effect::Pomodoro: return "Pomodoro";
        default: return nullptr;
    }
}

const char* reportedEffect(const State& state) {
    if (state.effect != Effect::None) return effectName(state.effect);
    return state.candleLight ? kCandleLightEffect : nullptr;
}

bool setEffect(State& state, Effect effect) {
    if (state.effect == effect) return false;
    state.effect = effect;
    return true;
}

bool setBlownOut(State& state, bool on) {
    if (state.blownOut == on) return false;
    state.blownOut = on;
    return true;
}

bool usesAllCandles(Effect effect) {
    switch (effect) {
        case Effect::Emergency:
        case Effect::TrafficLight:
        case Effect::Beacon:
        case Effect::Strobe:
        case Effect::RedBlue:
        case Effect::Chaser:
        case Effect::Fireworks:
        case Effect::Pager:
        case Effect::RedCross:
        case Effect::PassBy:
        case Effect::Pong:
        case Effect::Pomodoro:
            return true;
        default:
            return false;
    }
}

bool setMorseText(State& state, const char* text) {
    char result[kMorseTextMax + 1] = {};
    int length = 0;
    auto add = [&](char c) {
        if (length >= kMorseTextMax) return;
        if (c == ' ' && (length == 0 || result[length - 1] == ' ')) return;  // no leading or double spaces
        result[length++] = c;
    };
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text); p != nullptr && *p != '\0'; p++) {
        unsigned char c = *p;
        if (c == 0xC3 && p[1] != '\0') {  // UTF-8 umlauts and sharp s
            const unsigned char next = *++p;
            if (next == 0x84 || next == 0xA4) { add('A'); add('E'); }
            else if (next == 0x96 || next == 0xB6) { add('O'); add('E'); }
            else if (next == 0x9C || next == 0xBC) { add('U'); add('E'); }
            else if (next == 0x9F) { add('S'); add('S'); }
            continue;
        }
        if (c >= 'a' && c <= 'z') c = static_cast<unsigned char>(c - 'a' + 'A');
        if (c == ' ' || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || std::strchr(".,?/-", c) != nullptr) add(static_cast<char>(c));
    }
    while (length > 0 && result[length - 1] == ' ') result[--length] = '\0';
    if (std::strcmp(result, state.morseText) == 0) return false;
    std::strcpy(state.morseText, result);
    return true;
}

bool setColor(State& state, uint8_t r, uint8_t g, uint8_t b) {
    // A colour ends Unruhig/Ersticken/Disco as well: what you pick is what you get.
    if (!state.candleLight && state.effect == Effect::None && state.color[0] == r && state.color[1] == g && state.color[2] == b)
        return false;
    state.candleLight = false;
    state.effect = Effect::None;
    state.color[0] = r;
    state.color[1] = g;
    state.color[2] = b;
    return true;
}

bool setCandleLight(State& state) {
    if (state.candleLight && state.effect == Effect::None) return false;
    state.candleLight = true;
    state.effect = Effect::None;
    return true;
}

bool setCandle(State& state, int candle, bool on, int adventCount) {
    if (candle < 0 || candle >= kCandles) return false;
    if (shouldBurn(state, candle, adventCount) == on && !state.automatic) return false;

    if (state.automatic) takeOverCurrentPicture(state, adventCount);
    if (on && !state.power) {
        // The wreath was off: only the switched candle comes on, not an old selection.
        for (bool& m : state.manual) m = false;
        state.power = true;
    }
    state.manual[candle] = on;
    return true;
}

Command parseCommand(const char* payload, unsigned length) {
    Command command;
    if (payload == nullptr || length == 0) return command;

    if (equalsIgnoringCase(payload, length, "ON") || equalsIgnoringCase(payload, length, "OFF")) {
        command.valid = true;
        command.on = length == 2;
        return command;
    }

    JsonDocument doc;
    if (deserializeJson(doc, payload, length) != DeserializationError::Ok) return command;
    const char* state = doc["state"] | static_cast<const char*>(nullptr);
    if (state == nullptr) return command;
    if (std::strcmp(state, "ON") == 0) command.on = true;
    else if (std::strcmp(state, "OFF") != 0) return command;
    command.valid = true;

    if (doc["brightness"].is<int>()) {
        int b = doc["brightness"].as<int>();
        command.hasBrightness = true;
        command.brightness = static_cast<uint8_t>(b < 0 ? 0 : (b > 255 ? 255 : b));
    }
    JsonObjectConst color = doc["color"];
    if (!color.isNull() && color["r"].is<int>() && color["g"].is<int>() && color["b"].is<int>()) {
        command.hasColor = true;
        const char* keys[3] = {"r", "g", "b"};
        for (int i = 0; i < 3; i++) {
            const int v = color[keys[i]].as<int>();
            command.color[i] = static_cast<uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v));
        }
    }
    const char* effect = doc["effect"] | static_cast<const char*>(nullptr);
    if (effect != nullptr) {
        if (std::strcmp(effect, kCandleLightEffect) == 0) {
            command.candleLight = true;
        } else {
            for (Effect e : kEffects) {
                if (std::strcmp(effect, effectName(e)) == 0) {
                    command.hasEffect = true;
                    command.effect = e;
                }
            }
        }
    }
    return command;
}

}  // namespace control
