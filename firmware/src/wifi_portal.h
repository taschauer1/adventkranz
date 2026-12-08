#pragma once

// Pure helpers for the WiFi setup portal (no Arduino), tested on the host.

#include <cstdint>
#include <string>

namespace portal {

// Opens the setup network once the wreath has been without WiFi this long.
constexpr uint32_t kOpenAfterMillis = 2UL * 60UL * 1000UL;

// True once WiFi has been down for at least `after` (downSince = 0 means: connected). Wrap-around safe.
bool shouldOpen(uint32_t downSince, uint32_t now, uint32_t after = kOpenAfterMillis);

// Text for HTML element content and attribute values.
std::string escapeHtml(const std::string& text);

// Form values from the setup page: WPA2 allows 1-32 bytes SSID and 8-63 bytes passphrase, empty means an open network.
bool validSsid(const std::string& ssid);
bool validPassword(const std::string& password);

}  // namespace portal
