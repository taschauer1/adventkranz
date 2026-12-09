#include "ha_mqtt.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <mqtt_client.h>

#include <atomic>
#include <cstring>

namespace ha {

namespace {

// Fixed topics: there is one wreath, and the broker's ACL for its login is written against these.
constexpr const char* kBase = "adventkranz";
constexpr const char* kAvailability = "adventkranz/status";
constexpr const char* kDiscoveryPrefix = "homeassistant";
constexpr const char* kHaStatus = "homeassistant/status";

constexpr uint32_t kRssiEveryMillis = 60 * 1000UL;

struct Raw {
    char topic[48];
    char payload[160];
    uint16_t length;
};

esp_mqtt_client_handle_t client = nullptr;
QueueHandle_t queue = nullptr;
std::atomic<bool> connected{false};
const char* version = "";
std::atomic<bool> announce{false};  // send discovery, availability and all states from loop()

// Last payload sent per state topic, so publish() only sends changes.
enum Slot { kWreath, kCandle1, kAutomatic = kCandle1 + control::kCandles, kOfficeHours, kCalendar, kBlownOut, kMorseText, kFirmware, kShining, kSlots };
String sent[kSlots];
uint32_t lastRssi = 0;

void onEvent(void*, esp_event_base_t, int32_t id, void* data) {
    auto* event = static_cast<esp_mqtt_event_handle_t>(data);
    switch (id) {
        case MQTT_EVENT_CONNECTED:
            Serial.println("[mqtt] connected");
            esp_mqtt_client_subscribe(client, "adventkranz/+/set", 0);
            esp_mqtt_client_subscribe(client, "adventkranz/selbsttest/press", 0);
            esp_mqtt_client_subscribe(client, kHaStatus, 0);
            connected = true;
            announce = true;
            break;
        case MQTT_EVENT_DISCONNECTED:
            Serial.println("[mqtt] disconnected");
            connected = false;
            break;
        case MQTT_EVENT_ERROR:
            if (event->error_handle != nullptr && event->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED)
                Serial.printf("[mqtt] connection refused (%d) - check user and password\n",
                              event->error_handle->connect_return_code);
            else
                Serial.println("[mqtt] connection error");
            break;
        case MQTT_EVENT_DATA: {
            // Commands are tiny; a message split over several events is not one of ours.
            if (event->total_data_len != event->data_len) break;
            Raw raw{};
            if (event->topic_len <= 0 || event->topic_len >= static_cast<int>(sizeof raw.topic)) break;
            if (event->data_len >= static_cast<int>(sizeof raw.payload)) break;
            std::memcpy(raw.topic, event->topic, event->topic_len);
            std::memcpy(raw.payload, event->data, event->data_len);
            raw.length = static_cast<uint16_t>(event->data_len);
            xQueueSend(queue, &raw, 0);
            break;
        }
        default:
            break;
    }
}

void send(const char* topic, const String& payload, bool retain) {
    esp_mqtt_client_publish(client, topic, payload.c_str(), static_cast<int>(payload.length()), 0, retain ? 1 : 0);
}

// --- discovery ------------------------------------------------------------------------------------

void addDevice(JsonDocument& doc) {
    JsonObject device = doc["device"].to<JsonObject>();
    device["identifiers"].add("adventkranz");
    device["name"] = "Adventkranz";
    device["model"] = "Git-Graph-Adventkranz, ESP32-C3 SuperMini";
    device["sw_version"] = version;
    doc["availability_topic"] = kAvailability;
}

void sendConfig(const char* component, const char* object, JsonDocument& doc) {
    addDevice(doc);
    char topic[96];
    snprintf(topic, sizeof topic, "%s/%s/%s/%s/config", kDiscoveryPrefix, component, kBase, object);
    String payload;
    serializeJson(doc, payload);
    send(topic, payload, true);
}

void announceEntities() {
    {
        JsonDocument doc;
        doc["name"] = nullptr;  // the device name: "Adventkranz"
        doc["unique_id"] = "adventkranz_kranz";
        doc["default_entity_id"] = "light.adventkranz";
        doc["icon"] = "mdi:pine-tree";
        doc["schema"] = "json";
        doc["state_topic"] = "adventkranz/kranz/state";
        doc["command_topic"] = "adventkranz/kranz/set";
        doc["brightness"] = true;
        doc["supported_color_modes"].add("rgb");
        doc["effect"] = true;
        doc["effect_list"].add(control::kCandleLightEffect);
        for (control::Effect e : control::kEffects) doc["effect_list"].add(control::effectName(e));
        sendConfig("light", "kranz", doc);
    }
    for (int i = 1; i <= control::kCandles; i++) {
        JsonDocument doc;
        char buffer[48];
        snprintf(buffer, sizeof buffer, "Kerze %d", i);
        doc["name"] = buffer;
        snprintf(buffer, sizeof buffer, "adventkranz_kerze_%d", i);
        doc["unique_id"] = buffer;
        snprintf(buffer, sizeof buffer, "light.adventkranz_kerze_%d", i);
        doc["default_entity_id"] = buffer;
        doc["icon"] = "mdi:candle";
        snprintf(buffer, sizeof buffer, "adventkranz/kerze%d/state", i);
        doc["state_topic"] = buffer;
        snprintf(buffer, sizeof buffer, "adventkranz/kerze%d/set", i);
        doc["command_topic"] = buffer;
        snprintf(buffer, sizeof buffer, "kerze%d", i);
        sendConfig("light", buffer, doc);
    }
    {
        JsonDocument doc;
        doc["name"] = "Automatik (Adventkalender)";
        doc["unique_id"] = "adventkranz_automatik";
        doc["default_entity_id"] = "switch.adventkranz_automatik";
        doc["icon"] = "mdi:calendar-star";
        doc["state_topic"] = "adventkranz/automatik/state";
        doc["command_topic"] = "adventkranz/automatik/set";
        sendConfig("switch", "automatik", doc);
    }
    {
        JsonDocument doc;
        doc["name"] = "Bürozeiten beachten";
        doc["unique_id"] = "adventkranz_buerozeiten";
        doc["default_entity_id"] = "switch.adventkranz_buerozeiten";
        doc["icon"] = "mdi:briefcase-clock";
        doc["state_topic"] = "adventkranz/buerozeiten/state";
        doc["command_topic"] = "adventkranz/buerozeiten/set";
        sendConfig("switch", "buerozeiten", doc);
    }
    {
        // Whether light is visible right now: the wreath switch stays on outside office hours, this one does not.
        JsonDocument doc;
        doc["name"] = "Leuchtet gerade";
        doc["unique_id"] = "adventkranz_leuchtet";
        doc["default_entity_id"] = "binary_sensor.adventkranz_leuchtet";
        doc["device_class"] = "light";
        doc["state_topic"] = "adventkranz/leuchtet/state";
        sendConfig("binary_sensor", "leuchtet", doc);
    }
    {
        JsonDocument doc;
        doc["name"] = "Ausgeblasen";
        doc["unique_id"] = "adventkranz_ausgeblasen";
        doc["default_entity_id"] = "switch.adventkranz_ausgeblasen";
        doc["icon"] = "mdi:weather-windy";
        doc["state_topic"] = "adventkranz/ausgeblasen/state";
        doc["command_topic"] = "adventkranz/ausgeblasen/set";
        sendConfig("switch", "ausgeblasen", doc);
    }
    {
        // Command topic follows the pattern adventkranz/+/set, so broker ACL and bridge need no change.
        JsonDocument doc;
        doc["name"] = "Aufflackern";
        doc["unique_id"] = "adventkranz_aufflackern";
        doc["default_entity_id"] = "button.adventkranz_aufflackern";
        doc["icon"] = "mdi:fire";
        doc["command_topic"] = "adventkranz/aufflackern/set";
        sendConfig("button", "aufflackern", doc);
    }
    {
        // Upper case is what the wreath keeps; umlauts become AE/OE/UE, other characters are dropped.
        JsonDocument doc;
        doc["name"] = "Morsetext";
        doc["unique_id"] = "adventkranz_morsetext";
        doc["default_entity_id"] = "text.adventkranz_morsetext";
        doc["icon"] = "mdi:message-text";
        doc["state_topic"] = "adventkranz/morsetext/state";
        doc["command_topic"] = "adventkranz/morsetext/set";
        doc["min"] = 0;
        doc["max"] = control::kMorseTextMax;
        doc["pattern"] = "^[A-Za-zÄÖÜäöüß0-9 .,?/-]*$";
        sendConfig("text", "morsetext", doc);
    }
    {
        // Topics follow adventkranz/+/set and adventkranz/+/state, so broker ACL and bridge need no change.
        JsonDocument doc;
        doc["name"] = "Firmware";
        doc["unique_id"] = "adventkranz_firmware";
        doc["default_entity_id"] = "update.adventkranz_firmware";
        doc["device_class"] = "firmware";
        doc["entity_category"] = "config";
        doc["title"] = "Adventkranz-Firmware";
        doc["state_topic"] = "adventkranz/firmware/state";
        doc["command_topic"] = "adventkranz/firmware/set";
        doc["payload_install"] = "install";
        sendConfig("update", "firmware", doc);
    }
    {
        JsonDocument doc;
        doc["name"] = "Nach Update suchen";
        doc["unique_id"] = "adventkranz_updatesuche";
        doc["default_entity_id"] = "button.adventkranz_nach_update_suchen";
        doc["icon"] = "mdi:cloud-search";
        doc["entity_category"] = "config";
        doc["command_topic"] = "adventkranz/updatesuche/set";
        sendConfig("button", "updatesuche", doc);
    }
    {
        JsonDocument doc;
        doc["name"] = "LED-Test";
        doc["unique_id"] = "adventkranz_selbsttest";
        doc["default_entity_id"] = "button.adventkranz_led_test";
        doc["icon"] = "mdi:led-strip-variant";
        doc["entity_category"] = "diagnostic";
        doc["command_topic"] = "adventkranz/selbsttest/press";
        sendConfig("button", "selbsttest", doc);
    }
    {
        JsonDocument doc;
        doc["name"] = "Kerzen laut Kalender";
        doc["unique_id"] = "adventkranz_kalender";
        doc["default_entity_id"] = "sensor.adventkranz_kerzen_laut_kalender";
        doc["icon"] = "mdi:calendar-month";
        doc["entity_category"] = "diagnostic";
        doc["state_topic"] = "adventkranz/kalender/state";
        sendConfig("sensor", "kalender", doc);
    }
    {
        JsonDocument doc;
        doc["name"] = "WLAN-Signal";
        doc["unique_id"] = "adventkranz_rssi";
        doc["default_entity_id"] = "sensor.adventkranz_wlan_signal";
        doc["device_class"] = "signal_strength";
        doc["unit_of_measurement"] = "dBm";
        doc["state_class"] = "measurement";
        doc["entity_category"] = "diagnostic";
        doc["state_topic"] = "adventkranz/rssi/state";
        sendConfig("sensor", "rssi", doc);
    }
    send(kAvailability, "online", true);
}

// --- state ----------------------------------------------------------------------------------------

void sendIfChanged(Slot slot, const char* topic, const String& payload) {
    if (sent[slot] == payload) return;
    send(topic, payload, true);
    sent[slot] = payload;
}

const char* onOff(bool on) { return on ? "ON" : "OFF"; }

}  // namespace

bool start(const Config& config) {
    if (config.uri == nullptr || config.uri[0] == '\0') {
        Serial.println("[mqtt] disabled (MQTT_URI empty)");
        return false;
    }
    const bool secure = std::strncmp(config.uri, "wss://", 6) == 0 || std::strncmp(config.uri, "mqtts://", 8) == 0;
    if (secure && (config.rootCa == nullptr || config.rootCa[0] == '\0')) {
        Serial.println("[mqtt] MQTT_ROOT_CA missing - not connecting without a certificate check");
        return false;
    }

    version = config.version != nullptr ? config.version : "";
    queue = xQueueCreate(8, sizeof(Raw));

    esp_mqtt_client_config_t mqtt{};
    mqtt.uri = config.uri;
    mqtt.client_id = "adventkranz";
    mqtt.username = config.username;
    mqtt.password = config.password;
    if (secure) mqtt.cert_pem = config.rootCa;
    mqtt.lwt_topic = kAvailability;
    mqtt.lwt_msg = "offline";
    mqtt.lwt_retain = 1;
    mqtt.keepalive = 60;
    mqtt.buffer_size = 1536;  // discovery payloads are around 600 bytes
    mqtt.task_stack = 6144;

    client = esp_mqtt_client_init(&mqtt);
    if (client == nullptr) {
        Serial.println("[mqtt] invalid configuration");
        return false;
    }
    esp_mqtt_client_register_event(client, static_cast<esp_mqtt_event_id_t>(ESP_EVENT_ANY_ID), onEvent, nullptr);
    esp_mqtt_client_start(client);
    Serial.printf("[mqtt] connecting to %s\n", config.uri);
    return true;
}

bool poll(Message& message) {
    if (queue == nullptr) return false;
    Raw raw;
    while (xQueueReceive(queue, &raw, 0) == pdTRUE) {
        const char* topic = raw.topic;
        if (std::strcmp(topic, kHaStatus) == 0) {
            // Home Assistant restarted: it forgets discovered entities that are not retained, so send again.
            if (raw.length == 6 && std::memcmp(raw.payload, "online", 6) == 0) announce = true;
            continue;
        }

        message = Message{};
        message.command = control::parseCommand(raw.payload, raw.length);

        if (std::strcmp(topic, "adventkranz/selbsttest/press") == 0) {
            message.target = Target::SelfTest;
            return true;
        }
        if (std::strcmp(topic, "adventkranz/firmware/set") == 0) {  // update entity, payload "install"
            if (raw.length == 7 && std::memcmp(raw.payload, "install", 7) == 0) {
                message.target = Target::FirmwareInstall;
                return true;
            }
            continue;
        }
        if (std::strcmp(topic, "adventkranz/updatesuche/set") == 0) {  // button, payload "PRESS"
            message.target = Target::FirmwareCheck;
            return true;
        }
        if (std::strcmp(topic, "adventkranz/aufflackern/set") == 0) {  // button, payload "PRESS"
            message.target = Target::Flare;
            return true;
        }
        if (std::strcmp(topic, "adventkranz/morsetext/set") == 0) {  // free text, not ON/OFF
            message.target = Target::MorseText;
            const uint16_t length = raw.length < sizeof message.text ? raw.length : sizeof message.text - 1;
            std::memcpy(message.text, raw.payload, length);
            message.text[length] = '\0';
            return true;
        }
        if (!message.command.valid) {
            Serial.printf("[mqtt] ignoring invalid command on %s\n", topic);
            continue;
        }
        if (std::strcmp(topic, "adventkranz/kranz/set") == 0) message.target = Target::Wreath;
        else if (std::strcmp(topic, "adventkranz/automatik/set") == 0) message.target = Target::Automatic;
        else if (std::strcmp(topic, "adventkranz/buerozeiten/set") == 0) message.target = Target::OfficeHours;
        else if (std::strcmp(topic, "adventkranz/ausgeblasen/set") == 0) message.target = Target::BlownOut;
        else if (std::strncmp(topic, "adventkranz/kerze", 17) == 0 && topic[17] >= '1' &&
                 topic[17] <= '0' + control::kCandles && std::strcmp(topic + 18, "/set") == 0) {
            message.target = Target::Candle;
            message.candle = topic[17] - '1';
        } else {
            continue;
        }
        return true;
    }
    return false;
}

bool isConnected() { return connected.load(); }

void publish(const Report& report) {
    if (client == nullptr || !connected) return;

    if (announce.exchange(false)) {
        announceEntities();
        for (String& s : sent) s = "";
        lastRssi = 0;
    }

    const control::State& state = *report.state;
    {
        JsonDocument doc;
        doc["state"] = onOff(state.power);
        doc["brightness"] = state.brightness;
        doc["color_mode"] = "rgb";
        // Under Kerzenlicht the picker shows the flame colour, not the last chosen one.
        const control::State flame{};
        const uint8_t* rgb = state.candleLight ? flame.color : state.color;
        JsonObject color = doc["color"].to<JsonObject>();
        color["r"] = rgb[0];
        color["g"] = rgb[1];
        color["b"] = rgb[2];
        const char* effect = control::reportedEffect(state);
        if (effect != nullptr) doc["effect"] = effect;
        else doc["effect"] = nullptr;
        String payload;
        serializeJson(doc, payload);
        sendIfChanged(kWreath, "adventkranz/kranz/state", payload);
    }
    for (int i = 0; i < control::kCandles; i++) {
        char topic[32];
        snprintf(topic, sizeof topic, "adventkranz/kerze%d/state", i + 1);
        sendIfChanged(static_cast<Slot>(kCandle1 + i), topic, onOff(report.burning[i]));
    }
    sendIfChanged(kAutomatic, "adventkranz/automatik/state", onOff(state.automatic));
    sendIfChanged(kOfficeHours, "adventkranz/buerozeiten/state", onOff(state.officeHours));
    sendIfChanged(kBlownOut, "adventkranz/ausgeblasen/state", onOff(state.blownOut));
    sendIfChanged(kShining, "adventkranz/leuchtet/state", onOff(report.shining));
    sendIfChanged(kMorseText, "adventkranz/morsetext/state", state.morseText);
    if (report.firmwareState != nullptr) sendIfChanged(kFirmware, "adventkranz/firmware/state", report.firmwareState);
    if (report.adventCount >= 0) sendIfChanged(kCalendar, "adventkranz/kalender/state", String(report.adventCount));

    if (lastRssi == 0 || millis() - lastRssi >= kRssiEveryMillis) {
        lastRssi = millis() | 1;
        send("adventkranz/rssi/state", String(report.rssi), false);
    }
}

}  // namespace ha
