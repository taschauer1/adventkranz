#include "ota_logic.h"

#include <ArduinoJson.h>

#include <cstring>

namespace otalogic {

namespace {

// Splits "1.2.3" into numbers; false for anything else.
bool parse(const char* version, long parts[3]) {
    parts[0] = parts[1] = parts[2] = 0;
    if (version == nullptr || *version == '\0' || std::strlen(version) > kMaxVersion) return false;
    int index = 0;
    long value = 0;
    bool digits = false;
    for (const char* p = version;; p++) {
        if (*p >= '0' && *p <= '9') {
            value = value * 10 + (*p - '0');
            if (value > 99999) return false;
            digits = true;
        } else if (*p == '.' || *p == '\0') {
            if (!digits || index > 2) return false;
            parts[index++] = value;
            value = 0;
            digits = false;
            if (*p == '\0') return true;
        } else {
            return false;
        }
    }
}

bool isBase64(const char* text) {
    if (*text == '\0') return false;
    for (const char* p = text; *p != '\0'; p++) {
        const char c = *p;
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' ||
                        c == '/' || c == '=';
        if (!ok) return false;
    }
    return true;
}

}  // namespace

bool isValidVersion(const char* version) {
    long parts[3];
    return parse(version, parts);
}

int compareVersions(const char* a, const char* b) {
    long pa[3], pb[3];
    const bool va = parse(a, pa);
    const bool vb = parse(b, pb);
    if (!va || !vb) return (va ? 1 : 0) - (vb ? 1 : 0);  // invalid is the oldest
    for (int i = 0; i < 3; i++) {
        if (pa[i] != pb[i]) return pa[i] < pb[i] ? -1 : 1;
    }
    return 0;
}

Manifest parseManifest(const char* json, size_t length, uint32_t maxSize) {
    Manifest manifest;
    JsonDocument doc;
    if (json == nullptr || deserializeJson(doc, json, length) != DeserializationError::Ok) return manifest;

    const char* version = doc["version"] | static_cast<const char*>(nullptr);
    const char* signature = doc["signature"] | static_cast<const char*>(nullptr);
    if (version == nullptr || !isValidVersion(version)) return manifest;
    if (signature == nullptr || std::strlen(signature) > kMaxSignature || !isBase64(signature)) return manifest;
    if (!doc["size"].is<uint32_t>()) return manifest;
    const uint32_t size = doc["size"].as<uint32_t>();
    if (size == 0 || size > maxSize) return manifest;

    std::strcpy(manifest.version, version);
    std::strcpy(manifest.signature, signature);
    manifest.size = size;
    const char* summary = doc["summary"] | "";
    std::strncpy(manifest.summary, summary, kMaxSummary);
    manifest.valid = true;
    return manifest;
}

}  // namespace otalogic
