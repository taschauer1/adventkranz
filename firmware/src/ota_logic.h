#pragma once

#include <cstddef>
#include <cstdint>

// Pure parts of the firmware update, unit tested natively: versions and the release manifest.
namespace otalogic {

// Versions look like 1.2.3 (one to three numbers). Anything else, e.g. a local build without version, counts as
// older than every release. Returns <0, 0 or >0 like strcmp.
int compareVersions(const char* a, const char* b);
bool isValidVersion(const char* version);

constexpr size_t kMaxVersion = 16;
constexpr size_t kMaxSignature = 128;  // base64 of a DER ECDSA P-256 signature is at most 96 characters
constexpr size_t kMaxSummary = 200;

// manifest.json of a release: {"version":"1.2.0","size":1012345,"signature":"<base64>","summary":"..."}.
// The signature (ECDSA P-256 over the SHA-256 of firmware.bin) is checked on the device, not here.
struct Manifest {
    bool valid = false;
    char version[kMaxVersion + 1] = {};
    uint32_t size = 0;
    char signature[kMaxSignature + 1] = {};
    char summary[kMaxSummary + 1] = {};
};

// Rejects anything that is not a plausible manifest: bad JSON, missing fields, invalid version, size 0 or above
// maxSize (the update partition), signature with characters outside base64.
Manifest parseManifest(const char* json, size_t length, uint32_t maxSize);

}  // namespace otalogic
