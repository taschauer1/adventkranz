// Advent wreath for the dev office: lights one LED candle per Advent Sunday and lets them flicker. Home Assistant
// can switch the wreath, single candles and the calendar automatic over MQTT and choose colours and effects.

#include <Arduino.h>
#include <FastLED.h>
#include <Preferences.h>
#include <WiFi.h>
#include <time.h>

#if __has_include("config.h")
#include "config.h"
#define LOCAL_CONFIG 1  // access data from config.h are copied to flash on the first start
#else
#include "config.example.h"
#endif

// Set by GitHub Actions from the tag (v1.2.0 -> "1.2.0"); empty for local builds.
#ifndef FIRMWARE_VERSION
#define FIRMWARE_VERSION ""
#endif
#ifndef FIRMWARE_RELEASES_URL
#define FIRMWARE_RELEASES_URL "https://github.com/taschauer1/adventkranz/releases"
#endif

// Older config.h files from before the Home Assistant support.
// Older config.h files from before the WiFi setup network.
#ifndef SETUP_AP_NAME
#define SETUP_AP_NAME "Adventkranz-Einrichtung"
#define SETUP_AP_PASSWORD ""
#endif

#ifndef MQTT_URI
#define MQTT_URI ""
#define MQTT_USERNAME ""
#define MQTT_PASSWORD ""
#define MQTT_ROOT_CA ""
#endif

#include <ArduinoJson.h>

#include "advent.h"
#include "control.h"
#include "device_settings.h"
#include "firmware_key.h"
#include "flicker.h"
#include "github_roots.h"
#include "ha_mqtt.h"
#include "letsencrypt_roots.h"
#include "morse.h"
#include "ota.h"
#include "schedule.h"
#include "selftest.h"
#include "wifi_setup.h"

namespace {

constexpr int kCandles = control::kCandles;
constexpr uint32_t kSeeds[kCandles] = {0x1A2B3C4Du, 0x5E6F7081u, 0x92A3B4C5u, 0xD6E7F809u};
constexpr uint32_t kIgnitionGapMillis = 1200;      // candles are lit one after another
constexpr uint32_t kFrameMillis = 16;
constexpr uint32_t kPublishMillis = 250;
constexpr uint32_t kSaveDelayMillis = 2000;        // write settings to flash once things have settled
constexpr uint32_t kSelfTestStepMillis = 400;

CRGB leds[kCandles];

struct Candle {
    bool lit = false;
    uint32_t ignitedAt = 0;
};
Candle candles[kCandles];
uint32_t lastIgnition = 0;

float level = 0.0f;  // global fade for office hours, 0..1
bool shining = false;  // light visible right now, for the sensor "Leuchtet gerade"

control::State settings;
Preferences preferences;
bool dirty = false;
uint32_t dirtyAt = 0;

int adventCount = -1;  // candles according to the calendar, -1 until the clock is set
bool selfTestRequested = false;
bool flareRequested = false;  // button "Aufflackern": every burning candle flares up once

String serialLine;

const schedule::Config officeHours{OFFICE_START_MINUTE, OFFICE_END_MINUTE, OFFICE_WEEKENDS};

// --- settings in flash ----------------------------------------------------------------------------

void loadSettings() {
    preferences.begin("kranz", true);
    settings.power = preferences.getBool("power", settings.power);
    settings.brightness = preferences.getUChar("bright", settings.brightness);
    settings.automatic = preferences.getBool("auto", settings.automatic);
    settings.officeHours = preferences.getBool("office", settings.officeHours);
    const uint8_t manual = preferences.getUChar("manual", 0);
    for (int i = 0; i < kCandles; i++) settings.manual[i] = (manual >> i) & 1;
    settings.candleLight = preferences.getBool("candle", settings.candleLight);
    const uint8_t effect = preferences.getUChar("effect", 0);
    settings.effect = effect <= static_cast<uint8_t>(control::kLastEffect) ? static_cast<control::Effect>(effect) : control::Effect::None;
    settings.blownOut = preferences.getBool("blown", false);
    if (preferences.isKey("morse")) control::setMorseText(settings, preferences.getString("morse").c_str());
    const uint32_t color = preferences.getUInt("color", 0xFF9628);  // = the default in control::State
    settings.color[0] = (color >> 16) & 0xFF;
    settings.color[1] = (color >> 8) & 0xFF;
    settings.color[2] = color & 0xFF;
    preferences.end();
    Serial.printf("[settings] power %d, brightness %u, automatic %d, office hours %d, manual 0x%x\n", settings.power,
                  settings.brightness, settings.automatic, settings.officeHours, manual);
}

void saveSettings() {
    uint8_t manual = 0;
    for (int i = 0; i < kCandles; i++) manual |= (settings.manual[i] ? 1 : 0) << i;
    preferences.begin("kranz", false);
    preferences.putBool("power", settings.power);
    preferences.putUChar("bright", settings.brightness);
    preferences.putBool("auto", settings.automatic);
    preferences.putBool("office", settings.officeHours);
    preferences.putUChar("manual", manual);
    preferences.putBool("candle", settings.candleLight);
    preferences.putUChar("effect", static_cast<uint8_t>(settings.effect));
    preferences.putBool("blown", settings.blownOut);
    preferences.putString("morse", settings.morseText);
    preferences.putUInt("color", (uint32_t(settings.color[0]) << 16) | (uint32_t(settings.color[1]) << 8) | settings.color[2]);
    preferences.end();
    Serial.println("[settings] saved");
}

void changed() {
    dirty = true;
    dirtyAt = millis();
}

// --- commands -------------------------------------------------------------------------------------

int calendarCount() { return adventCount < 0 ? 0 : adventCount; }

// Natural flame (effect Kerzenlicht) or the flame tinted with the colour from Home Assistant.
flicker::Rgb flameColor(float brightness) {
    if (settings.candleLight) return flicker::flameColor(brightness);
    return flicker::tintedColor({settings.color[0], settings.color[1], settings.color[2]}, brightness);
}

void apply(const ha::Message& message) {
    const control::Command& c = message.command;
    bool change = false;
    switch (message.target) {
        case ha::Target::Wreath:
            if (c.on && c.hasBrightness) change |= control::setBrightness(settings, c.brightness == 0 ? 1 : c.brightness);
            if (c.on && c.hasColor) change |= control::setColor(settings, c.color[0], c.color[1], c.color[2]);
            if (c.on && c.candleLight) change |= control::setCandleLight(settings);
            if (c.on && c.hasEffect) change |= control::setEffect(settings, c.effect);
            change |= control::setPower(settings, c.on);
            break;
        case ha::Target::Candle:
            change = control::setCandle(settings, message.candle, c.on, calendarCount());
            break;
        case ha::Target::Automatic:
            change = control::setAutomatic(settings, c.on, calendarCount());
            break;
        case ha::Target::OfficeHours:
            change = control::setOfficeHours(settings, c.on);
            break;
        case ha::Target::SelfTest:
            selfTestRequested = true;
            break;
        case ha::Target::BlownOut:
            change = control::setBlownOut(settings, c.on);
            break;
        case ha::Target::Flare:
            flareRequested = true;
            break;
        case ha::Target::MorseText:
            change = control::setMorseText(settings, message.text);
            break;
        case ha::Target::FirmwareInstall:
            ota::install();
            break;
        case ha::Target::FirmwareCheck:
            ota::checkNow();
            break;
    }
    if (change) changed();
}

// Reads lines from the serial port: "TEST" (LED self test), "WIFI:FORGET" (drop the saved network), "SET ..." and
// "SHOW" (access data, see device_settings.h), "RESTART", "OTA:CHECK", "OTA:INSTALL" and "OTA:URL <manifest>" (test).
void readSerial() {
    while (Serial.available() > 0) {
        const char c = static_cast<char>(Serial.read());
        if (c == '\n' || c == '\r') {
            serialLine.trim();
            if (serialLine.equalsIgnoreCase("TEST")) {
                selfTestRequested = true;
            } else if (serialLine.equalsIgnoreCase("WIFI:FORGET")) {
                wifisetup::forget();
            } else if (serialLine.equalsIgnoreCase("RESTART")) {
                ESP.restart();
            } else if (serialLine.equalsIgnoreCase("OTA:CHECK")) {
                ota::checkNow();
            } else if (serialLine.equalsIgnoreCase("OTA:INSTALL")) {
                ota::install();
            } else if (serialLine.startsWith("OTA:URL ")) {
                ota::installFrom(serialLine.substring(8));
            } else if (serialLine.length() > 0) {
                devicesettings::handleSerial(serialLine);
            }
            serialLine = "";
        } else if (serialLine.length() < 256) {
            serialLine += c;
        }
    }
}

// Returns false while the clock has not been set by NTP yet.
bool currentTime(advent::Date& date, int& weekday, int& minuteOfDay) {
#ifdef ADVENT_FAKE_DATE
    // Simulator/test: -DADVENT_FAKE_DATE=20261224
    date = {ADVENT_FAKE_DATE / 10000, (ADVENT_FAKE_DATE / 100) % 100, ADVENT_FAKE_DATE % 100};
    weekday = advent::dayOfWeek(date);
    minuteOfDay = 12 * 60;
    return true;
#else
    tm now{};
    if (!getLocalTime(&now, 0) || now.tm_year < 120) return false;
    date = {now.tm_year + 1900, now.tm_mon + 1, now.tm_mday};
    weekday = now.tm_wday;
    minuteOfDay = now.tm_hour * 60 + now.tm_min;
    return true;
#endif
}

uint8_t outputBrightness(float fade) {
    return static_cast<uint8_t>(LED_MAX_BRIGHTNESS * (settings.brightness / 255.0f) * fade);
}

// --- rendering ------------------------------------------------------------------------------------

constexpr uint32_t kMorseUnitMillis = 150;

// When the current effect started (Sonnenaufgang runs from there); reset on every change of effect.
control::Effect shownEffect = control::Effect::None;
uint32_t effectSince = 0;
int faultyCandle = -1;  // Wackelkontakt: the burning candle with the bad contact, changes every 20 s

// A burning candle under the current effect; b is the flame brightness (flicker and ignition).
flicker::Rgb litColor(int candle, float b, uint32_t now) {
    switch (settings.effect) {
        case control::Effect::Disco: return flicker::discoColor(candle, now);
        case control::Effect::Christmas: return flicker::christmasColor(kSeeds[candle], now);
        case control::Effect::Thunderstorm: return flicker::thunderstormColor(candle, now);
        case control::Effect::Sunrise: return flicker::sunriseColor(now - effectSince);
        case control::Effect::Matrix: return flicker::matrixColor(kSeeds[candle], now);
        case control::Effect::Breathe: return flameColor(flicker::breathe(now));
        case control::Effect::Neon: {
            // Pink tube, or the chosen colour if there is one.
            const flicker::Rgb tube = settings.candleLight ? flicker::Rgb{255, 20, 140}
                                                           : flicker::Rgb{settings.color[0], settings.color[1], settings.color[2]};
            return flicker::neonColor(kSeeds[candle], now - effectSince, tube);
        }
        case control::Effect::LooseContact:
            return flameColor(candle == faultyCandle ? b * flicker::looseContact(kSeeds[candle], now) : b);
        case control::Effect::Heartbeat: return flicker::heartbeatColor(now);
        case control::Effect::Campfire: return flicker::campfireColor(kSeeds[candle], now);
        case control::Effect::Fireflies: return flicker::fireflyColor(kSeeds[candle], now);
        case control::Effect::Morse:
            // All candles send together; between the signals a faint glow so you see where the candles are.
            return flameColor(morse::signal(settings.morseText, now, kMorseUnitMillis) ? 1.0f : 0.06f);
        default: return flameColor(b);
    }
}

void render() {
    const uint32_t now = millis();
    if (settings.effect != shownEffect) {
        shownEffect = settings.effect;
        effectSince = now;
    }

    advent::Date today{};
    int weekday = 0;
    int minuteOfDay = 0;
    const bool hasTime = currentTime(today, weekday, minuteOfDay);
    adventCount = hasTime ? advent::litCandles(today) : -1;

    if (!hasTime && settings.automatic) {
        shining = settings.power;
        // Waiting for the time: the first candle glows faintly.
        const float pulse = 0.08f + 0.06f * sinf(static_cast<float>(now) / 600.0f);
        const flicker::Rgb c = flameColor(pulse);
        fill_solid(leds, kCandles, CRGB::Black);
        if (settings.power) leds[0] = CRGB(c.r, c.g, c.b);
        FastLED.setBrightness(outputBrightness(1.0f));
        FastLED.show();
        return;
    }

    // Without the time the office hours are unknown; manual candles burn anyway.
    bool active = !settings.officeHours || !hasTime || schedule::isActive(officeHours, weekday, minuteOfDay);
#ifdef ADVENT_FAKE_DATE
    active = true;
#endif
    shining = control::isShining(settings, calendarCount(), active);
    const float target = active ? 1.0f : 0.0f;
    level += (target - level) * 0.01f;  // ~1.5 s fade at 60 fps

    bool burn[kCandles];
    int newest = -1;
    for (int i = 0; i < kCandles; i++) {
        burn[i] = control::shouldBurn(settings, i, calendarCount());
        if (burn[i]) newest = i;
    }

    int burning[kCandles];
    int burningCount = 0;
    for (int i = 0; i < kCandles; i++) {
        if (burn[i]) burning[burningCount++] = i;
    }
    faultyCandle = burningCount > 0 ? burning[(now / 20000) % burningCount] : -1;

    float agitation = 0.0f;
    if (settings.effect == control::Effect::Restless) agitation = 1.0f;
    if (settings.effect == control::Effect::Choke) agitation = 0.6f;
    const int blownOut = settings.blownOut ? newest : -1;

    if (flareRequested) {
        flareRequested = false;
        for (Candle& candle : candles) {
            if (candle.lit) candle.ignitedAt = now;  // runs the match-like ignition envelope again
        }
    }

    for (int i = 0; i < kCandles; i++) {
        const bool shouldBurn = burn[i] && i != blownOut;
        Candle& candle = candles[i];

        if (shouldBurn && !candle.lit && now - lastIgnition >= kIgnitionGapMillis) {
            candle.lit = true;
            candle.ignitedAt = now;
            lastIgnition = now;
        } else if (!shouldBurn) {
            candle.lit = false;
        }

        if (candle.lit) {
            float b = flicker::brightness(kSeeds[i], now, agitation) * flicker::ignition(now - candle.ignitedAt);
            if (settings.effect == control::Effect::Choke) b *= 0.3f;  // small flame, but never out
            if (b > 1.0f) b = 1.0f;
            const flicker::Rgb c = litColor(i, b, now);
            leds[i] = CRGB(c.r, c.g, c.b);
        } else if (i == blownOut) {
            const flicker::Rgb c = flicker::smokeColor(kSeeds[i], now);
            leds[i] = CRGB(c.r, c.g, c.b);
        } else {
            leds[i] = CRGB::Black;
        }
    }

    // Blue lights, Ampel and Lauflicht need all four candles: they show while the wreath is on, whatever the calendar says.
    if (settings.power && control::usesAllCandles(settings.effect)) {
        for (int i = 0; i < kCandles; i++) {
            flicker::Rgb c{0, 0, 0};
            switch (settings.effect) {
                case control::Effect::Emergency: c = flicker::emergencyColor(i, now); break;
                case control::Effect::TrafficLight: c = flicker::trafficLightColor(i, now); break;
                case control::Effect::Beacon: c = flicker::beaconColor(i, now); break;
                case control::Effect::Strobe: c = flicker::strobeColor(i, now); break;
                case control::Effect::RedBlue: c = flicker::redBlueColor(i, now); break;
                case control::Effect::Chaser: c = flicker::chaserColor(i, now); break;
                case control::Effect::Fireworks: c = flicker::fireworksColor(i, now); break;
                case control::Effect::Pager: c = flicker::pagerColor(now); break;
                case control::Effect::RedCross: c = flicker::redCrossColor(i, now); break;
                case control::Effect::PassBy: c = flicker::passByColor(i, now); break;
                case control::Effect::Pong: c = flicker::pongColor(i, now); break;
                case control::Effect::Pomodoro: {
                    const flicker::Pomodoro p = flicker::pomodoro(i, now - effectSince);
                    if (p.inBreak) {
                        const float v = flicker::breathe(now);
                        c = {static_cast<uint8_t>(20 * v), static_cast<uint8_t>(255 * v), static_cast<uint8_t>(60 * v)};
                    } else if (p.lit) {
                        c = flameColor(flicker::brightness(kSeeds[i], now, 0.0f));
                    }
                    break;
                }
                default: break;
            }
            leds[i] = CRGB(c.r, c.g, c.b);
        }
    }

    // Sternschnuppe: a white-blue streak over all four candles, on top of whatever burns.
    if (settings.power && settings.effect == control::Effect::ShootingStar) {
        for (int i = 0; i < kCandles; i++) {
            const float v = flicker::shootingStar(i, now);
            if (v > 0.0f) leds[i] = blend(leds[i], CRGB(220, 230, 255), static_cast<uint8_t>(v * 255));
        }
    }

    FastLED.setBrightness(outputBrightness(level));
    FastLED.show();
}

void runSelfTest() {
    selftest::run(leds, kCandles, kSelfTestStepMillis);
    // Light the candles again one after another, as after switching on.
    for (Candle& candle : candles) candle.lit = false;
}

void publishState() {
    ha::Report report{};
    report.state = &settings;
    for (int i = 0; i < kCandles; i++) report.burning[i] = control::shouldBurn(settings, i, calendarCount());
    report.adventCount = adventCount;
    report.rssi = WiFi.RSSI();
    report.shining = shining;

    // The update entity: rebuilt only when the update status changed.
    static uint32_t firmwareRevision = UINT32_MAX;
    static String firmwareState;
    if (ota::revision() != firmwareRevision) {
        firmwareRevision = ota::revision();
        const ota::Status s = ota::status();
        JsonDocument doc;
        doc["installed_version"] = s.installed;
        doc["latest_version"] = s.latest.length() > 0 ? s.latest : s.installed;
        doc["in_progress"] = s.inProgress;
        if (s.inProgress && s.percent >= 0) doc["update_percentage"] = s.percent;
        else doc["update_percentage"] = nullptr;
        String summary = s.summary;
        if (s.error.length() > 0) summary = s.error + (summary.length() > 0 ? "\n\n" + summary : "");
        if (summary.length() > 0) doc["release_summary"] = summary;
        if (s.releaseUrl.length() > 0) doc["release_url"] = s.releaseUrl;
        firmwareState = "";
        serializeJson(doc, firmwareState);
    }
    report.firmwareState = firmwareState.c_str();
    ha::publish(report);
}

devicesettings::Values accessData;  // from flash, must outlive WiFi and MQTT (they keep the pointers)

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("[adventkranz] starting");

    FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, kCandles);
    FastLED.setMaxPowerInVoltsAndMilliamps(5, LED_MAX_MILLIAMPS);
    FastLED.clear(true);

    loadSettings();
#ifdef LOCAL_CONFIG
    devicesettings::seed({WIFI_SSID, WIFI_PASSWORD, MQTT_URI, MQTT_USERNAME, MQTT_PASSWORD, SETUP_AP_PASSWORD});
#endif
    accessData = devicesettings::load();

    wifisetup::begin({WIFI_SSID, WIFI_PASSWORD, SETUP_AP_NAME, accessData.setupApPassword.c_str()});
    configTzTime(TIMEZONE, NTP_SERVER_1, NTP_SERVER_2);

    // WiFi and NTP come up in the background meanwhile.
    runSelfTest();

    ota::start({FIRMWARE_VERSION, FIRMWARE_RELEASES_URL, GITHUB_ROOTS LETSENCRYPT_ROOTS, FIRMWARE_PUBLIC_KEY});
    const char* version = FIRMWARE_VERSION[0] != '\0' ? FIRMWARE_VERSION : "lokal";
    ha::start({accessData.mqttUri.c_str(), accessData.mqttUser.c_str(), accessData.mqttPassword.c_str(), MQTT_ROOT_CA, version});
}

void loop() {
    static uint32_t lastFrame = 0;
    static uint32_t lastPublish = 0;
    static wl_status_t lastWifi = WL_IDLE_STATUS;

    readSerial();
    wifisetup::loop();
    ota::loop();
    if (ha::isConnected()) ota::confirm();

    ha::Message message;
    while (ha::poll(message)) apply(message);

    if (selfTestRequested) {
        selfTestRequested = false;
        runSelfTest();
    }

    const wl_status_t wifi = WiFi.status();
    if (wifi != lastWifi) {
        Serial.printf("[wifi] status %d%s\n", wifi, wifi == WL_CONNECTED ? " (connected)" : "");
        lastWifi = wifi;
    }

    if (millis() - lastFrame >= kFrameMillis) {
        lastFrame = millis();
        render();
    }

    if (millis() - lastPublish >= kPublishMillis) {
        lastPublish = millis();
        publishState();
    }

    if (dirty && millis() - dirtyAt >= kSaveDelayMillis) {
        dirty = false;
        saveSettings();
    }
}
