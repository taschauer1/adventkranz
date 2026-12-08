#pragma once

// Copy to config.h (ignored by git) and fill in. Without config.h the build uses this file,
// which is enough for the simulator (no MQTT).

// --- WiFi -----------------------------------------------------------------------------------------
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""
// Without WiFi for two minutes the wreath opens this network with a page to enter a new WLAN (see README).
// The password needs at least 8 characters; empty = no setup network.
#define SETUP_AP_NAME "Adventkranz-Einrichtung"
#define SETUP_AP_PASSWORD ""

// --- Time -----------------------------------------------------------------------------------------
#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.google.com"
#define TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"  // Europe/Vienna

// --- Office hours ---------------------------------------------------------------------------------
#define OFFICE_START_MINUTE (7 * 60)  // 07:00
#define OFFICE_END_MINUTE (18 * 60)   // 18:00
#define OFFICE_WEEKENDS false

// --- LEDs -----------------------------------------------------------------------------------------
#define LED_DATA_PIN 4
#define LED_MAX_MILLIAMPS 500
#define LED_MAX_BRIGHTNESS 200  // 0..255

// --- Home Assistant via MQTT (leave MQTT_URI empty to run without) --------------------------------
// wss:// on port 443 gets through networks that only let HTTPS out; on the same LAN mqtt://host:1883 works.
// Entities appear in Home Assistant on their own (MQTT discovery), see README.
#include "letsencrypt_roots.h"
#define MQTT_URI ""                   // e.g. "wss://homeassistant.example.org/mqtt"
#define MQTT_USERNAME ""
#define MQTT_PASSWORD ""
#define MQTT_ROOT_CA LETSENCRYPT_ROOTS  // PEM of the broker's root CA, required for wss:// and mqtts://
