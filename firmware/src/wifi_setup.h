#pragma once

// WiFi with a setup network: connects to the stored network (or the one from config.h). If that fails for two minutes,
// the wreath opens its own WiFi (apName, WPA2 with apPassword) with a page to enter a new network - no flashing needed.
// The wreath keeps trying the old network meanwhile and closes the setup network once it is back.

namespace wifisetup {

struct Config {
    const char* defaultSsid;      // from config.h, used until a network is saved on the setup page
    const char* defaultPassword;
    const char* apName;           // name of the setup network
    const char* apPassword;       // at least 8 characters, otherwise there is no setup network
};

void begin(const Config& config);
void loop();
bool portalOpen();

// Forgets the network saved on the setup page and restarts (serial command WIFI:FORGET).
void forget();

}  // namespace wifisetup
