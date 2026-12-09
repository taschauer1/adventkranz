#pragma once

#include <cstdint>

// What the wreath should show, as set from Home Assistant (or the defaults without it). Pure logic without
// Arduino dependencies so it can be unit tested natively.
namespace control {

constexpr int kCandles = 4;

// Effects on top of the colour (Kerzenlicht or a colour from Home Assistant), selectable in Home Assistant.
enum class Effect : uint8_t {
    None = 0,
    Restless = 1,  // "Unruhig": the flames flicker nervously
    Choke = 2,     // "Ersticken": small, weak flames (e.g. too much CO2 in the room)
    Disco = 3,     // "Disco": every candle runs through the colours
    Heartbeat = 4,     // "Herzschlag": red heartbeat
    Emergency = 5,     // "Einsatz": blue double flashes on all four candles
    Morse = 6,         // "Morse": the candles send morseText
    Campfire = 7,      // "Lagerfeuer": red-orange flames with sparks
    TrafficLight = 8,  // "Ampel": traffic light on all four candles
    Fireflies = 9,     // "Glühwürmchen": dark, now and then a yellow-green glow
    Beacon = 10,       // "Drehspiegel": a blue beam turns round all four candles
    Strobe = 11,       // "Blitzer": blue triple flashes with white flashes in between, all four candles
    RedBlue = 12,      // "Rot-Blau": red and blue alternating, all four candles
    Christmas = 13,    // "Christbaum": twinkling red, green and gold
    Thunderstorm = 14, // "Gewitter": dark blue with lightning
    Chaser = 15,       // "Lauflicht": a dot runs round all four candles
    Sunrise = 16,      // "Sonnenaufgang": dark red to warm white over ten minutes
    Matrix = 17,       // "Matrix": falling green drops
    Breathe = 18,      // "Atmen": slowly brighter and darker in the chosen colour
    Fireworks = 19,    // "Feuerwerk": rockets burst into coloured sparks, all four candles
    ShootingStar = 20, // "Sternschnuppe": calm flames, now and then a streak over all four candles
    Neon = 21,         // "Neonröhre": flickers on like an old tube, then glows pink (or in the chosen colour)
    LooseContact = 22, // "Wackelkontakt": one burning candle keeps dropping out
    Pager = 23,        // "Alarmierung": yellow pager beeps, all four candles
    RedCross = 24,     // "Rotes Kreuz": red and white swapping, all four candles
    PassBy = 25,       // "Vorbeifahrt": an emergency vehicle passes from candle 1 to 4
    Pong = 26,         // "Pong": a ball bounces between candle 1 and 4
    Pomodoro = 27,     // "Pomodoro": 25 min focus with candles going out, 5 min break
};
// The stored value is the enum number, so never renumber; new effects get the next number.
constexpr Effect kLastEffect = Effect::Pomodoro;

// Every selectable effect, in the order Home Assistant lists them (after Kerzenlicht): calm, mood, colourful, signals,
// Red Cross and blue lights.
constexpr Effect kEffects[] = {
    Effect::Restless,  Effect::Choke,     Effect::Breathe,      Effect::Campfire,     Effect::Heartbeat,
    Effect::Fireflies, Effect::Christmas, Effect::Thunderstorm, Effect::Sunrise,      Effect::ShootingStar,
    Effect::Disco,     Effect::Fireworks, Effect::Neon,         Effect::Chaser,       Effect::Pong,
    Effect::Matrix,    Effect::LooseContact, Effect::Morse,     Effect::TrafficLight, Effect::Pomodoro,
    Effect::RedCross,  Effect::Pager,     Effect::Emergency,    Effect::PassBy,       Effect::Beacon,
    Effect::Strobe,    Effect::RedBlue,
};

// Effects that use all four candles while the wreath is on, regardless of the calendar.
bool usesAllCandles(Effect effect);

// Longest morse text in bytes (Home Assistant limits the input to this many characters).
constexpr int kMorseTextMax = 32;

struct State {
    bool power = true;         // the whole wreath on/off
    uint8_t brightness = 255;  // overall brightness, scaled into LED_MAX_BRIGHTNESS
    bool automatic = true;     // candles follow the Advent calendar
    bool officeHours = true;   // fade out outside office hours
    bool manual[kCandles] = {false, false, false, false};  // used while automatic is off
    bool candleLight = true;   // effect "Kerzenlicht": natural flame colour; false = flames tinted with color
    uint8_t color[3] = {255, 150, 40};  // RGB chosen in Home Assistant, only used while candleLight is false
    Effect effect = Effect::None;
    bool blownOut = false;     // switch "Ausgeblasen": the newest burning candle is out and smokes
    char morseText[kMorseTextMax + 1] = "FROHE WEIHNACHTEN";  // what the effect "Morse" sends
};

// Name of the effect that returns to the natural flame colour (also shown in Home Assistant).
constexpr const char* kCandleLightEffect = "Kerzenlicht";

// Effect names as Home Assistant shows them; nullptr for Effect::None.
const char* effectName(Effect effect);
// The effect Home Assistant shows: the extra effect, else Kerzenlicht, else none (a chosen colour).
const char* reportedEffect(const State& state);

// Whether candle i should burn: nothing while power is off, the first adventCount candles in automatic mode,
// otherwise the manual selection.
bool shouldBurn(const State& state, int candle, int adventCount);

// Whether the wreath actually shows light right now (sensor "Leuchtet gerade"): off when switched off, outside
// office hours with "Bürozeiten beachten" on (officeTime = now inside office hours, true while the clock is unknown),
// or when no candle burns. The blown-out candle only smokes; effects that use all four candles always show.
bool isShining(const State& state, int adventCount, bool officeTime);

// Commands. Each returns true if the state changed.
bool setPower(State& state, bool on);
bool setBrightness(State& state, uint8_t brightness);
// Switching automatic off keeps the candles that burn right now, so nothing jumps.
bool setAutomatic(State& state, bool on, int adventCount);
bool setOfficeHours(State& state, bool on);
// A colour from Home Assistant tints the flames (and leaves the effect Kerzenlicht).
bool setColor(State& state, uint8_t r, uint8_t g, uint8_t b);
// Back to the natural flame colour (and no extra effect); the chosen colour is kept for later.
bool setCandleLight(State& state);
// Unruhig/Ersticken/Disco; the colour stays as it is.
bool setEffect(State& state, Effect effect);
bool setBlownOut(State& state, bool on);
// Text for the effect "Morse" (UTF-8 from Home Assistant): upper case, umlauts as AE/OE/UE, SS for sharp s, only
// characters with a morse code and single spaces, at most kMorseTextMax bytes.
bool setMorseText(State& state, const char* text);
// Like a thermostat: switching one candle takes over the current picture as manual and turns automatic off.
// Switching a candle on also turns the wreath on.
bool setCandle(State& state, int candle, bool on, int adventCount);

// A command payload from Home Assistant: "ON"/"OFF", or JSON like {"state":"ON","brightness":120}.
struct Command {
    bool valid = false;
    bool on = false;
    bool hasBrightness = false;
    uint8_t brightness = 0;
    bool hasColor = false;      // {"color":{"r":..,"g":..,"b":..}}
    uint8_t color[3] = {0, 0, 0};
    bool candleLight = false;   // {"effect":"Kerzenlicht"}
    bool hasEffect = false;     // {"effect":"Unruhig"|...} (see kEffects); unknown effects are ignored
    Effect effect = Effect::None;
};
Command parseCommand(const char* payload, unsigned length);

}  // namespace control
