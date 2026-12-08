#pragma once

#include <Arduino.h>

// Firmware updates over the internet. A background task reads manifest.json of the latest GitHub release (version,
// size, signature), checks it a minute after start and every six hours. Installing downloads firmware.bin into the
// other app partition, checks the ECDSA P-256 signature over its SHA-256 and only then boots it. The new firmware
// starts on probation: it must call confirm() (after reaching MQTT) within five minutes, otherwise - or after a crash -
// the bootloader goes back to the previous firmware.
namespace ota {

struct Config {
    const char* installedVersion;  // "1.2.0"; empty for local builds (then every release counts as newer)
    const char* releasesUrl;       // https://github.com/<owner>/<repo>/releases
    const char* rootCa;            // PEM bundle for github.com and the download host
    const char* publicKey;         // PEM of the signing key
};

void start(const Config& config);

void checkNow();
// Installs the latest release found by the last check.
void install();
// Test over USB: install from any manifest URL (http or https); firmware.bin is expected next to it.
void installFrom(const String& manifestUrl);

// The running firmware works (call once MQTT is connected). Ends the probation of a new firmware.
void confirm();
// Rolls back if the probation runs out. Call from loop().
void loop();

struct Status {
    String installed;  // never empty ("0.0.0" for local builds)
    String latest;     // empty until a check succeeded
    String summary;    // first line of the release notes
    String releaseUrl;
    bool inProgress = false;
    int percent = -1;  // -1 = unknown
    String error;      // last failure, empty if none
};
Status status();
// Increases on every change of status(), so callers can publish only changes.
uint32_t revision();

}  // namespace ota
