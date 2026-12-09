#pragma once

#include "control.h"

// Home Assistant over MQTT with discovery. Uses the esp-mqtt client of the Arduino core in its own task, so
// a slow broker never stalls the flame animation; commands are queued and picked up by poll() in loop().
// Works over mqtt://, mqtts://, ws:// and wss:// - wss:// on port 443 gets through networks that only let
// HTTPS out.
namespace ha {

struct Config {
    const char* uri;       // e.g. "wss://homeassistant.example.org/mqtt"; empty disables MQTT
    const char* username;
    const char* password;
    const char* rootCa;    // PEM, required for mqtts:// and wss:// - certificates are always checked
    const char* version;   // firmware version shown on the device in Home Assistant
};

enum class Target {
    Wreath,
    Candle,
    Automatic,
    OfficeHours,
    SelfTest,
    BlownOut,  // switch "Ausgeblasen"
    Flare,     // button "Aufflackern"
    MorseText, // text "Morsetext"
    FirmwareInstall,  // update entity "Firmware": install
    FirmwareCheck,    // button "Nach Update suchen"
};

struct Message {
    Target target;
    int candle;  // 0..3 for Target::Candle
    control::Command command;
    char text[128];  // raw payload for Target::MorseText (UTF-8, not yet cleaned up)
};

// Returns false (and logs why) if MQTT is disabled or the configuration is incomplete.
bool start(const Config& config);

// Next command from Home Assistant, if any. Call from loop().
bool poll(Message& message);

// What Home Assistant shows. Call from loop() as often as you like: only changes are sent, everything again
// after a (re)connect and when Home Assistant restarts. adventCount < 0 while the clock is not set.
struct Report {
    const control::State* state;
    bool burning[control::kCandles];
    int adventCount;
    int rssi;
    bool shining;  // light actually visible right now (office hours, calendar, effects)
    const char* firmwareState;  // JSON for the update entity (installed_version, latest_version, ...)
};
void publish(const Report& report);

// Whether the broker connection is up (a new firmware counts as working once it is).
bool isConnected();

}  // namespace ha
