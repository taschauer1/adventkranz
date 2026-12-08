#include "ota.h"

#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_ota_ops.h>
#include <mbedtls/base64.h>
#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>

#include <atomic>
#include <memory>

#include "ota_logic.h"

// Arduino marks a new firmware as good right after start unless this returns true; ota::confirm() does it later.
extern "C" bool verifyRollbackLater() { return true; }

namespace ota {

namespace {

constexpr uint32_t kFirstCheckMillis = 60UL * 1000;
constexpr uint32_t kCheckEveryMillis = 6UL * 60 * 60 * 1000;
constexpr uint32_t kRetryMillis = 30UL * 60 * 1000;
constexpr uint32_t kProbationMillis = 5UL * 60 * 1000;
constexpr uint32_t kStallMillis = 30UL * 1000;  // download aborts after this long without data
constexpr size_t kMaxManifest = 2048;

constexpr uint32_t kCheck = 1;
constexpr uint32_t kInstall = 2;
constexpr uint32_t kInstallFrom = 4;

Config cfg{};
TaskHandle_t task = nullptr;
SemaphoreHandle_t mutex = nullptr;
Status current;
otalogic::Manifest latestManifest;  // guarded by mutex, valid after a successful check
String testUrl;                     // guarded by mutex
std::atomic<uint32_t> rev{0};

bool onProbation = false;
uint32_t probationStart = 0;

template <typename F>
void update(F change) {
    xSemaphoreTake(mutex, portMAX_DELAY);
    change(current);
    xSemaphoreGive(mutex);
    rev++;
}

String manifestUrl() { return String(cfg.releasesUrl) + "/latest/download/manifest.json"; }

// Opens url with redirects (GitHub sends release files to another host). The client must outlive http.
bool open(HTTPClient& http, std::unique_ptr<WiFiClient>& client, const String& url) {
    if (url.startsWith("https://")) {
        auto* secure = new WiFiClientSecure();
        secure->setCACert(cfg.rootCa);  // certificates are always checked
        client.reset(secure);
    } else if (url.startsWith("http://")) {
        client.reset(new WiFiClient());  // only for installFrom(); the signature still protects the image
    } else {
        return false;
    }
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setRedirectLimit(5);
    http.setTimeout(15000);
    http.setUserAgent("adventkranz");
    return http.begin(*client, url);
}

bool fetchManifest(const String& url, otalogic::Manifest& manifest, String& error) {
    HTTPClient http;
    std::unique_ptr<WiFiClient> client;
    if (!open(http, client, url)) {
        error = "Ungültige Adresse";
        return false;
    }
    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        error = code == HTTP_CODE_NOT_FOUND ? "Kein Release gefunden" : "Abruf fehlgeschlagen (" + String(code) + ")";
        http.end();
        return false;
    }
    const String body = http.getSize() > static_cast<int>(kMaxManifest) ? String() : http.getString();
    http.end();
    const esp_partition_t* target = esp_ota_get_next_update_partition(nullptr);
    manifest = otalogic::parseManifest(body.c_str(), body.length(), target != nullptr ? target->size : 0);
    if (!manifest.valid) {
        error = "Manifest ungültig";
        return false;
    }
    return true;
}

void check() {
    otalogic::Manifest manifest;
    String error;
    if (!fetchManifest(manifestUrl(), manifest, error)) {
        Serial.printf("[ota] check failed: %s\n", error.c_str());
        const bool noRelease = error == "Kein Release gefunden";  // not a failure, there is just nothing yet
        update([&](Status& s) { s.error = noRelease ? String() : "Update-Suche fehlgeschlagen: " + error; });
        return;
    }
    Serial.printf("[ota] latest release %s (installed %s)\n", manifest.version, cfg.installedVersion);
    xSemaphoreTake(mutex, portMAX_DELAY);
    latestManifest = manifest;
    xSemaphoreGive(mutex);
    update([&](Status& s) {
        s.latest = manifest.version;
        s.summary = manifest.summary;
        s.releaseUrl = String(cfg.releasesUrl) + "/tag/v" + manifest.version;
        if (s.error.startsWith("Update-Suche")) s.error = "";
    });
}

bool verifySignature(const uint8_t hash[32], const char* signatureBase64, String& error) {
    uint8_t signature[otalogic::kMaxSignature];
    size_t length = 0;
    if (mbedtls_base64_decode(signature, sizeof signature, &length,
                              reinterpret_cast<const unsigned char*>(signatureBase64), strlen(signatureBase64)) != 0) {
        error = "Signatur ungültig";
        return false;
    }
    mbedtls_pk_context key;
    mbedtls_pk_init(&key);
    const int parsed = mbedtls_pk_parse_public_key(&key, reinterpret_cast<const unsigned char*>(cfg.publicKey),
                                                   strlen(cfg.publicKey) + 1);
    const bool ok = parsed == 0 && mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, hash, 32, signature, length) == 0;
    mbedtls_pk_free(&key);
    if (!ok) error = parsed != 0 ? "Schlüssel in der Firmware ungültig" : "Signatur passt nicht";
    return ok;
}

// Downloads, writes and verifies; true means the new firmware boots on the next restart.
bool download(const String& url, const otalogic::Manifest& manifest, String& error) {
    HTTPClient http;
    std::unique_ptr<WiFiClient> client;
    if (!open(http, client, url)) {
        error = "Ungültige Adresse";
        return false;
    }
    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        error = "Download fehlgeschlagen (" + String(code) + ")";
        http.end();
        return false;
    }
    const int length = http.getSize();
    if (length != static_cast<int>(manifest.size)) {
        error = "Größe passt nicht zum Manifest";
        http.end();
        return false;
    }
    if (!Update.begin(manifest.size, U_FLASH)) {
        error = String("Kein Platz: ") + Update.errorString();
        http.end();
        return false;
    }

    mbedtls_sha256_context sha;
    mbedtls_sha256_init(&sha);
    mbedtls_sha256_starts_ret(&sha, 0);
    std::unique_ptr<uint8_t[]> buffer(new uint8_t[2048]);
    WiFiClient* stream = http.getStreamPtr();
    uint32_t written = 0;
    uint32_t lastData = millis();
    int lastPercent = -1;
    bool ok = true;
    while (written < manifest.size) {
        const size_t available = stream->available();
        if (available == 0) {
            if (!stream->connected() || millis() - lastData > kStallMillis) {
                error = "Download abgebrochen";
                ok = false;
                break;
            }
            delay(5);
            continue;
        }
        size_t chunk = available < 2048 ? available : 2048;
        if (chunk > manifest.size - written) chunk = manifest.size - written;
        const size_t read = stream->readBytes(buffer.get(), chunk);
        if (read == 0) continue;
        mbedtls_sha256_update_ret(&sha, buffer.get(), read);
        if (Update.write(buffer.get(), read) != read) {
            error = String("Schreiben fehlgeschlagen: ") + Update.errorString();
            ok = false;
            break;
        }
        written += read;
        lastData = millis();
        const int percent = static_cast<int>(written * 100ULL / manifest.size);
        if (percent != lastPercent && percent % 5 == 0) {
            lastPercent = percent;
            update([&](Status& s) { s.percent = percent; });
        }
    }
    http.end();
    uint8_t hash[32];
    mbedtls_sha256_finish_ret(&sha, hash);
    mbedtls_sha256_free(&sha);

    if (ok && !verifySignature(hash, manifest.signature, error)) ok = false;
    if (!ok) {
        Update.abort();
        return false;
    }
    if (!Update.end()) {  // also checks the image header and sets the boot partition
        error = String("Abschluss fehlgeschlagen: ") + Update.errorString();
        return false;
    }
    return true;
}

void installNow(const String& manifestAt, bool fromLatestCheck) {
    otalogic::Manifest manifest;
    String error;
    String binaryUrl;
    if (fromLatestCheck) {
        xSemaphoreTake(mutex, portMAX_DELAY);
        manifest = latestManifest;
        xSemaphoreGive(mutex);
        if (!manifest.valid) {
            check();
            xSemaphoreTake(mutex, portMAX_DELAY);
            manifest = latestManifest;
            xSemaphoreGive(mutex);
        }
        if (!manifest.valid) return;  // check() reported why
        binaryUrl = String(cfg.releasesUrl) + "/download/v" + manifest.version + "/firmware.bin";
    } else {
        if (!fetchManifest(manifestAt, manifest, error)) {
            Serial.printf("[ota] test manifest: %s\n", error.c_str());
            update([&](Status& s) { s.error = "Installation fehlgeschlagen: " + error; });
            return;
        }
        binaryUrl = manifestAt.substring(0, manifestAt.lastIndexOf('/') + 1) + "firmware.bin";
    }

    Serial.printf("[ota] installing %s from %s\n", manifest.version, binaryUrl.c_str());
    update([](Status& s) {
        s.inProgress = true;
        s.percent = 0;
        s.error = "";
    });
    if (!download(binaryUrl, manifest, error)) {
        Serial.printf("[ota] install failed: %s\n", error.c_str());
        update([&](Status& s) {
            s.inProgress = false;
            s.percent = -1;
            s.error = "Installation fehlgeschlagen: " + error;
        });
        return;
    }
    Serial.printf("[ota] %s installed and signature ok - restarting\n", manifest.version);
    update([](Status& s) { s.percent = 100; });
    delay(3000);  // let MQTT send the last state
    ESP.restart();
}

void run(void*) {
    uint32_t nextCheck = 0;  // set once WiFi is up
    for (;;) {
        uint32_t bits = 0;
        xTaskNotifyWait(0, UINT32_MAX, &bits, pdMS_TO_TICKS(1000));
        if (WiFi.status() != WL_CONNECTED) continue;
        if (nextCheck == 0) nextCheck = millis() + kFirstCheckMillis;

        if (bits & kInstallFrom) {
            xSemaphoreTake(mutex, portMAX_DELAY);
            const String url = testUrl;
            xSemaphoreGive(mutex);
            installNow(url, false);
        } else if (bits & kInstall) {
            installNow(String(), true);
        } else if ((bits & kCheck) || static_cast<int32_t>(millis() - nextCheck) >= 0) {
            check();
            xSemaphoreTake(mutex, portMAX_DELAY);
            const bool found = latestManifest.valid;
            xSemaphoreGive(mutex);
            nextCheck = millis() + (found ? kCheckEveryMillis : kRetryMillis);
        }
    }
}

}  // namespace

void start(const Config& config) {
    cfg = config;
    mutex = xSemaphoreCreateMutex();
    current.installed = otalogic::isValidVersion(cfg.installedVersion) ? cfg.installedVersion : "0.0.0";

    esp_ota_img_states_t state;
    const esp_partition_t* running = esp_ota_get_running_partition();
    if (esp_ota_get_state_partition(running, &state) == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY) {
        onProbation = true;
        probationStart = millis();
        Serial.println("[ota] new firmware on probation - waiting for MQTT");
    }
    Serial.printf("[ota] version %s, partition %s\n", current.installed.c_str(), running->label);
    xTaskCreate(run, "ota", 16384, nullptr, 1, &task);
}

void checkNow() {
    if (task != nullptr) xTaskNotify(task, kCheck, eSetBits);
}

void install() {
    if (task != nullptr) xTaskNotify(task, kInstall, eSetBits);
}

void installFrom(const String& manifestUrl) {
    if (task == nullptr) return;
    xSemaphoreTake(mutex, portMAX_DELAY);
    testUrl = manifestUrl;
    xSemaphoreGive(mutex);
    xTaskNotify(task, kInstallFrom, eSetBits);
}

void confirm() {
    if (!onProbation) return;
    onProbation = false;
    esp_ota_mark_app_valid_cancel_rollback();
    Serial.println("[ota] new firmware confirmed");
}

void loop() {
    if (onProbation && millis() - probationStart > kProbationMillis) {
        Serial.println("[ota] new firmware did not reach MQTT - rolling back");
        esp_ota_mark_app_invalid_rollback_and_reboot();
        onProbation = false;  // only reached if there is nothing to go back to
    }
}

Status status() {
    xSemaphoreTake(mutex, portMAX_DELAY);
    Status copy = current;
    xSemaphoreGive(mutex);
    return copy;
}

uint32_t revision() { return rev.load(); }

}  // namespace ota
