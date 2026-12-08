#include "device_settings.h"

#include <Preferences.h>

namespace devicesettings {

namespace {

constexpr const char* kNamespace = "device";

struct Key {
    const char* command;  // as typed after SET
    const char* key;      // Preferences key
    bool secret;          // SHOW prints only whether it is set
};

constexpr Key kKeys[] = {
    {"MQTT_URI", "mqtt_uri", false},
    {"MQTT_USER", "mqtt_user", false},
    {"MQTT_PASS", "mqtt_pass", true},
    {"AP_PASS", "ap_pass", true},
};

void storeIfMissing(Preferences& prefs, const char* key, const char* value, const char* label) {
    if (value == nullptr || value[0] == '\0' || prefs.isKey(key)) return;
    prefs.putString(key, value);
    Serial.printf("[settings] %s from config.h stored in flash\n", label);
}

}  // namespace

void seed(const Defaults& defaults) {
    Preferences prefs;
    prefs.begin(kNamespace, false);
    storeIfMissing(prefs, "mqtt_uri", defaults.mqttUri, "MQTT_URI");
    storeIfMissing(prefs, "mqtt_user", defaults.mqttUser, "MQTT_USERNAME");
    storeIfMissing(prefs, "mqtt_pass", defaults.mqttPassword, "MQTT_PASSWORD");
    storeIfMissing(prefs, "ap_pass", defaults.setupApPassword, "SETUP_AP_PASSWORD");
    prefs.end();

    // The WiFi from config.h becomes the saved network, unless one was saved on the setup page already.
    Preferences wifi;
    wifi.begin("wifi", false);
    if (!wifi.isKey("ssid") && defaults.wifiSsid != nullptr && defaults.wifiSsid[0] != '\0') {
        wifi.putString("ssid", defaults.wifiSsid);
        wifi.putString("pass", defaults.wifiPassword != nullptr ? defaults.wifiPassword : "");
        Serial.println("[settings] WiFi from config.h stored in flash");
    }
    wifi.end();
}

Values load() {
    Preferences prefs;
    prefs.begin(kNamespace, true);
    Values values;
    values.mqttUri = prefs.getString("mqtt_uri", "");
    values.mqttUser = prefs.getString("mqtt_user", "");
    values.mqttPassword = prefs.getString("mqtt_pass", "");
    values.setupApPassword = prefs.getString("ap_pass", "");
    prefs.end();
    return values;
}

bool handleSerial(const String& line) {
    if (line.equalsIgnoreCase("SHOW")) {
        Preferences prefs;
        prefs.begin(kNamespace, true);
        for (const Key& k : kKeys) {
            const String value = prefs.getString(k.key, "");
            if (k.secret) Serial.printf("[settings] %s: %s\n", k.command, value.length() > 0 ? "(gesetzt)" : "(leer)");
            else Serial.printf("[settings] %s: %s\n", k.command, value.length() > 0 ? value.c_str() : "(leer)");
        }
        prefs.end();
        Preferences wifi;
        wifi.begin("wifi", true);
        Serial.printf("[settings] WIFI: %s\n", wifi.isKey("ssid") ? wifi.getString("ssid", "").c_str() : "(aus der Firmware)");
        wifi.end();
        return true;
    }
    if (!line.startsWith("SET ")) return false;

    const int space = line.indexOf(' ', 4);
    const String name = space < 0 ? line.substring(4) : line.substring(4, space);
    const String value = space < 0 ? String() : line.substring(space + 1);
    for (const Key& k : kKeys) {
        if (!name.equalsIgnoreCase(k.command)) continue;
        Preferences prefs;
        prefs.begin(kNamespace, false);
        if (value.length() == 0) prefs.remove(k.key);
        else prefs.putString(k.key, value);
        prefs.end();
        Serial.printf("[settings] %s %s - wirkt nach dem Neustart (RESTART)\n", k.command,
                      value.length() == 0 ? "geloescht" : "gespeichert");
        return true;
    }
    Serial.printf("[settings] unbekannt: %s (MQTT_URI, MQTT_USER, MQTT_PASS, AP_PASS)\n", name.c_str());
    return true;
}

}  // namespace devicesettings
