#include "wifi_setup.h"

#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>

#include "wifi_portal.h"

namespace wifisetup {

namespace {

// In setup mode: try the old network again (only without a client on the AP). Each try scans all channels and takes the
// setup network off the air for a few seconds, so not too often.
constexpr uint32_t kRetryMillis = 5UL * 60UL * 1000UL;
constexpr uint32_t kScanAgainMillis = 30UL * 1000UL;
constexpr uint32_t kCloseAfterMillis = 10UL * 1000UL;  // connected this long and nobody on the AP: close it

Config cfg{};
String ssid;
String password;
bool stored = false;

bool open = false;
uint32_t downSince = 1;
uint32_t connectedSince = 0;
uint32_t lastRetry = 0;
uint32_t lastScan = 0;
uint32_t restartAt = 0;

DNSServer dns;
WebServer server(80);

String esc(const String& text) {
    return String(portal::escapeHtml(text.c_str()).c_str());
}

void load() {
    Preferences prefs;
    prefs.begin("wifi", true);
    ssid = prefs.getString("ssid", "");
    password = prefs.getString("pass", "");
    prefs.end();
    stored = ssid.length() > 0;
    if (!stored) {
        ssid = cfg.defaultSsid;
        password = cfg.defaultPassword;
    }
}

void connect() {
    if (password.length() > 0) WiFi.begin(ssid.c_str(), password.c_str());
    else WiFi.begin(ssid.c_str());
}

String page(const String& title, const String& body) {
    return String("<!doctype html><html lang=\"de\"><head><meta charset=\"utf-8\">"
                  "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>") + esc(title) +
           "</title><style>"
           ":root{color-scheme:light dark;--ink:#111417;--muted:#5b6168;--line:#daddd8;--bg:#f5f6f3;--card:#fff;--accent:#3640d6}"
           "@media(prefers-color-scheme:dark){:root{--ink:#ecedee;--muted:#9aa0a8;--line:#2a2f36;--bg:#0e1013;--card:#171a1f;--accent:#8c94ff}}"
           "body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,sans-serif}"
           "main{max-width:420px;margin:0 auto;padding:24px 16px}"
           ".card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:20px;margin-top:16px}"
           "h1{font-size:24px;margin:0}p{color:var(--muted);margin:8px 0}"
           "label{display:block;font-weight:600;margin:14px 0 6px}"
           "input{box-sizing:border-box;width:100%;font:inherit;padding:10px 12px;border:1px solid var(--line);border-radius:8px;"
           "background:var(--card);color:var(--ink)}"
           "button{font:600 16px system-ui,sans-serif;padding:11px 16px;border-radius:8px;border:0;margin-top:16px;cursor:pointer;"
           "background:var(--accent);color:#fff;width:100%}"
           "button.quiet{background:transparent;color:var(--accent);border:1px solid var(--line)}"
           "ul{list-style:none;padding:0;margin:8px 0 0}li{padding:6px 0;border-top:1px solid var(--line);display:flex;justify-content:space-between}"
           "small{color:var(--muted)}li a{color:var(--accent);text-decoration:none}"
           "</style></head><body><main>" + body + "</main></body></html>";
}

void sendPage(int code, const String& title, const String& body) {
    server.sendHeader("Cache-Control", "no-store");
    server.send(code, "text/html; charset=utf-8", page(title, body));
}

void handleRoot() {
    String networks;
    const int count = WiFi.scanComplete();
    if (count > 0) {
        String seen = "\n";
        for (int i = 0; i < count && i < 20; i++) {
            const String name = WiFi.SSID(i);
            if (name.isEmpty() || seen.indexOf("\n" + name + "\n") >= 0) continue;
            seen += name + "\n";
            networks += "<li><a href=\"#\" data-n=\"" + esc(name) + "\">" + esc(name) + "</a><small>" + String(WiFi.RSSI(i)) + " dBm" +
                        (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? " · offen" : "") + "</small></li>";
        }
    }
    if (count != WIFI_SCAN_RUNNING && millis() - lastScan > kScanAgainMillis) {
        lastScan = millis();
        WiFi.scanNetworks(true);
    }

    String body = "<h1>Adventkranz</h1><p>Der Kranz findet sein WLAN „" + esc(ssid) +
                  "“ nicht. Tragen Sie ein neues Netz ein, er startet danach neu und verbindet sich damit.</p>"
                  "<form class=\"card\" method=\"post\" action=\"/save\">"
                  "<label for=\"s\">WLAN-Name</label><input id=\"s\" name=\"ssid\" maxlength=\"32\" required autocapitalize=\"off\" "
                  "autocomplete=\"off\" value=\"" + esc(ssid) + "\">"
                  "<label for=\"p\">Passwort</label><input id=\"p\" name=\"password\" type=\"password\" maxlength=\"63\" "
                  "autocomplete=\"off\" placeholder=\"leer bei offenem Netz\">"
                  "<button type=\"submit\">Speichern und verbinden</button></form>";
    body += "<div class=\"card\"><b>Netze in Reichweite</b>" +
            (networks.length() ? "<ul>" + networks + "</ul>" : String("<p>wird gesucht … Seite gleich neu laden.</p>")) + "</div>";
    // Tapping a network fills in its name.
    body += "<script>document.querySelectorAll(\"[data-n]\").forEach(a=>a.onclick=e=>{e.preventDefault();"
            "document.getElementById(\"s\").value=a.dataset.n;document.getElementById(\"p\").focus()})</script>";
    if (stored) {
        body += "<form class=\"card\" method=\"post\" action=\"/forget\"><p>Gespeichert ist „" + esc(ssid) +
                "“. Vergessen heißt: wieder das WLAN aus der Firmware verwenden.</p>"
                "<button class=\"quiet\" type=\"submit\">Gespeichertes Netz vergessen</button></form>";
    }
    sendPage(200, "Adventkranz einrichten", body);
}

void handleSave() {
    const String newSsid = server.arg("ssid");
    const String newPassword = server.arg("password");
    if (!portal::validSsid(newSsid.c_str()) || !portal::validPassword(newPassword.c_str())) {
        sendPage(400, "Ungültig",
                 "<h1>Bitte prüfen</h1><p>Der WLAN-Name braucht 1 bis 32 Zeichen, das Passwort 8 bis 63 (oder leer bei "
                 "offenem Netz).</p><p><a href=\"/\">Zurück</a></p>");
        return;
    }
    Preferences prefs;
    prefs.begin("wifi", false);
    prefs.putString("ssid", newSsid);
    prefs.putString("pass", newPassword);
    prefs.end();
    Serial.printf("[wifi] new network saved: %s\n", newSsid.c_str());
    sendPage(200, "Gespeichert",
             "<h1>Gespeichert</h1><p>Der Kranz startet neu und verbindet sich mit „" + esc(newSsid) +
             "“. Klappt das nicht, erscheint das Einrichtungs-WLAN nach zwei Minuten wieder.</p>");
    restartAt = millis() + 1500;
}

void handleForget() {
    Preferences prefs;
    prefs.begin("wifi", false);
    prefs.clear();
    prefs.end();
    Serial.println("[wifi] saved network forgotten");
    sendPage(200, "Vergessen", "<h1>Vergessen</h1><p>Der Kranz startet neu und verwendet wieder das WLAN aus der Firmware.</p>");
    restartAt = millis() + 1500;
}

void redirect() {
    // Phones check a fixed address to detect captive portals; any unknown path leads to the setup page.
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
}

void openPortal() {
    Serial.printf("[wifi] no connection to %s, opening setup network %s\n", ssid.c_str(), cfg.apName);
    open = true;
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false);  // stop the endless search for the old network, it would keep the setup network off the air
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(cfg.apName, cfg.apPassword);
    dns.start(53, "*", WiFi.softAPIP());
    static bool routes = false;  // the server keeps its handlers when it is stopped
    if (!routes) {
        routes = true;
        server.on("/", HTTP_GET, handleRoot);
        server.on("/save", HTTP_POST, handleSave);
        server.on("/forget", HTTP_POST, handleForget);
        server.onNotFound(redirect);
    }
    server.begin();
    lastScan = millis();
    WiFi.scanNetworks(true);
    lastRetry = millis();
}

void closePortal() {
    Serial.println("[wifi] connected again, closing setup network");
    open = false;
    server.stop();
    dns.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
}

}  // namespace

void begin(const Config& config) {
    cfg = config;
    load();
    Serial.printf("[wifi] network %s (%s)\n", ssid.c_str(), stored ? "saved on the setup page" : "from config.h");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    connect();
    downSince = millis() | 1;
}

void loop() {
    const uint32_t now = millis();
    if (restartAt && static_cast<int32_t>(now - restartAt) >= 0) ESP.restart();

    const bool connected = WiFi.status() == WL_CONNECTED;
    if (connected) {
        downSince = 0;
        if (!connectedSince) connectedSince = now | 1;
    } else {
        connectedSince = 0;
        if (!downSince) downSince = now | 1;
    }

    const bool canOpen = cfg.apPassword && strlen(cfg.apPassword) >= 8;
    if (!open && canOpen && portal::shouldOpen(downSince, now)) openPortal();
    if (!open) return;

    dns.processNextRequest();
    server.handleClient();

    const bool clients = WiFi.softAPgetStationNum() > 0;
    if (connected && !clients && !restartAt && now - connectedSince >= kCloseAfterMillis) {
        closePortal();
        return;
    }
    // Keep trying the old network, but not while someone is on the setup page (the scan would cut the AP off).
    if (!connected && !clients && now - lastRetry >= kRetryMillis) {
        lastRetry = now;
        connect();
    }
}

bool portalOpen() {
    return open;
}

void forget() {
    Preferences prefs;
    prefs.begin("wifi", false);
    prefs.clear();
    prefs.end();
    Serial.println("[wifi] saved network forgotten, restarting");
    delay(200);
    ESP.restart();
}

}  // namespace wifisetup
