#include "wifi_portal.h"

namespace portal {

bool shouldOpen(uint32_t downSince, uint32_t now, uint32_t after) {
    if (downSince == 0) return false;
    return static_cast<uint32_t>(now - downSince) >= after;
}

std::string escapeHtml(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c;
        }
    }
    return out;
}

bool validSsid(const std::string& ssid) {
    return !ssid.empty() && ssid.size() <= 32;
}

bool validPassword(const std::string& password) {
    return password.empty() || (password.size() >= 8 && password.size() <= 63);
}

}  // namespace portal
