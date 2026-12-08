#pragma once

#include <Arduino.h>

// Access data kept in flash (Preferences "device", WiFi in "wifi"), so the firmware itself holds no secrets and can be
// built and published by GitHub Actions. A build with a local config.h copies its values over on the first start
// (only values that are not stored yet); afterwards they are changed over the serial port, see README.
namespace devicesettings {

struct Values {
    String mqttUri;
    String mqttUser;
    String mqttPassword;
    String setupApPassword;
};

struct Defaults {
    const char* wifiSsid;
    const char* wifiPassword;
    const char* mqttUri;
    const char* mqttUser;
    const char* mqttPassword;
    const char* setupApPassword;
};

// Stores every non-empty default that is not stored yet. Call only for builds with a local config.h.
void seed(const Defaults& defaults);

// Stored values; an empty value means "not set".
Values load();

// Serial commands: "SET MQTT_URI <value>", "SET MQTT_USER ...", "SET MQTT_PASS ...", "SET AP_PASS ...", "SHOW".
// Returns false if the line is none of them. Changes take effect after a restart.
bool handleSerial(const String& line);

}  // namespace devicesettings
