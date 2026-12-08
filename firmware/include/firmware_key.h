#pragma once

// Public key (ECDSA P-256) that firmware updates must be signed with. The private key never goes into the repo; it
// signs releases in GitHub Actions (secret FIRMWARE_SIGNING_KEY). A new key needs one flash over USB.
#define FIRMWARE_PUBLIC_KEY \
    "-----BEGIN PUBLIC KEY-----\n" \
    "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEZO6K25xOB7S9JKn9hGF0SFxZJRqH\n" \
    "ozYJ1v1tCMkf/sP3INfU2uLTFykPI1I5VJeIE93/rkKFU/qCLyg+CNCAjA==\n" \
    "-----END PUBLIC KEY-----\n" \
    ""
