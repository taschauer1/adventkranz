# Adventkranz mit Build-Status

![Vorschau des Kranzes](docs/preview.png)

Ein 3D-gedruckter Adventkranz für das Dev-Büro, gestaltet als Git-Graph: Die main-Linie läuft im Kreis,
zwischen je zwei Kerzen zweigt ein Feature-Branch ab und mergt zurück, und die Kerzen stehen auf den Tags
`advent-1` bis `advent-4`. Ein HEAD-Ring wandert jeden Sonntag eine Kerze weiter. Ein ESP32-C3 zündet die LED-Kerzen selbst an: am 1. Advent eine,
am 2. zwei und so weiter, vom 24.12. bis zum 6.1. alle vier. Die Kerzen flackern jede für sich.

Außerhalb der Bürozeiten (Standard Mo–Fr 7–18 Uhr) blendet der Kranz aus.

Optional meldet er sich per MQTT bei Home Assistant: Kranz an/aus mit Helligkeit, einzelne Kerzen, Automatik,
Bürozeiten, Lichtfarbe und 27 Effekte lassen sich dort schalten (siehe [Home Assistant](#home-assistant)). Den
Build-Status zeigt er über Automationen in Home Assistant, zum Beispiel:

| Pipeline | Kranz |
|---|---|
| läuft | Effekt „Unruhig“: die Flammen flackern nervös |
| rot | Schalter „Ausgeblasen“: die zuletzt angezündete Kerze geht aus und qualmt |
| wieder grün | „Ausgeblasen“ aus: sie zündet neu, mit Streichholz-Aufflackern |

## Teile

| Teil | Anzahl | Hinweis |
|---|---|---|
| ESP32-C3 SuperMini | 1 | USB-C, WLAN |
| WS2812B auf Rundplatine (ca. 10 mm) | 4 | eine je Kerze |
| Widerstand 330 Ω | 1 | in die Datenleitung zur ersten LED |
| Elko 1000 µF / 10 V | 1 | zwischen 5 V und GND, nahe der ersten LED |
| Litze, Silikon, AWG 26 | ca. 2 m | 3 Adern |
| USB-C-Netzteil 5 V / 2 A | 1 | die Firmware begrenzt auf 500 mA |
| PLA graphit | ca. 250 g | Basisplatte |
| PLA weiß | ca. 60 g | main-Linie, Kerzensockel, Beschriftung |
| PLA rot und grün | wenig | Feature-Branches, Tag-Schrift, HEAD-Ring |
| PLA weiß | ca. 150 g | Kerzen (dieselbe Spule wie oben) |
| PETG transparent (oder PLA weiß) | wenig | Flammen |

## Verdrahtung

```
USB-C 5V ──┬──────────── VDD  Kerze 1 ── VDD Kerze 2 ── VDD Kerze 3 ── VDD Kerze 4
           │ 1000 µF
GND ───────┴──────────── GND  Kerze 1 ── GND Kerze 2 ── GND Kerze 3 ── GND Kerze 4

GPIO 4 ── 330 Ω ──────── DIN Kerze 1, DOUT ─ DIN Kerze 2, DOUT ─ DIN Kerze 3, DOUT ─ DIN Kerze 4
```

- Der ESP32-C3 bekommt 5 V über seine USB-C-Buchse. 5 V für die LEDs vom 5V-Pin des Boards.
- Die Kerzen sind in Reihe geschaltet. Die erste Kerze der Kette brennt ab dem 1. Advent, die vierte ab dem 4.
  Die Kette also in der Reihenfolge `advent-1` → `advent-4` verlegen (gegen den Uhrzeigersinn, von oben gesehen).
- Die Leitungen laufen im Kanal an der Unterseite der Basis und durch das Loch im Kerzensockel in die Kerze.
  Danach die vier Bögen der Kabelkanal-Abdeckung von unten in den Kanal drücken, dann fallen die Kabel beim
  Hochheben nicht heraus.
- 3,3 V auf der Datenleitung reichen bei kurzen Wegen. Flackert etwas wild: Pegelwandler 74AHCT125 dazwischen.

## Drucken

### Bambu Studio: fertiges Projekt

`cad/adventkranz.3mf` öffnen und drucken. Vierzehn Platten:

| Platte | Inhalt | Druckzeit, Material, Farbwechsel |
|---|---|---|
| 1 Kranz | Basis, Deckel Elektronikfach (graphit wie die Basis, links unten neben dem Ring) | ca. 6,7 h, 135 g, 61 Wechsel |
| 2 Kerzen | vier glatte Kerzen | ca. 4,7 h, 81 g, 46 Wechsel (rote Tags) |
| 3 Schneeflocken & Geschenke | sechs Schneeflocken, sechs Geschenk-Sockel | ca. 1,8 h, 15 g |
| 4 Reisig-Ring | Reisig-Ring, Schleifen-Lehre, Lametta-Wickeldorn | ca. 5,8 h, 100 g, einfarbig |
| 5 Kerzen mit Wachstropfen | Alternative zu Platte 2, nur eine der beiden drucken | ca. 5,0 h, 82 g, 46 Wechsel |
| 6, 7 RJ45-Kugeln rot / grün | je sechs Kugeln | je ca. 2,7 h, 45–50 g, ein Wechsel |
| 8 HEAD-Ringe | liegendes und aufrechtes Fähnchen, nur einen drucken, den anderen vor dem Slicen löschen | liegend ca. 30 min und ein Wechsel, aufrecht ca. 1,5 h und rund 40 Wechsel |
| 9 Flammen | vier Flammen aus transparentem PETG | ca. 50 min, 6 g, einfarbig |
| 10 Kerzen einfarbig | Alternative zu Platte 2: vier glatte Kerzen ohne eingelegten Tag, dazu Platte 12 | ca. 3,0 h, 81 g, einfarbig |
| 11 Kerzen einfarbig mit Wachstropfen | Alternative zu Platte 5, dazu Platte 12 | ca. 3,3 h, 82 g, einfarbig |
| 12 Tag-Ringe | vier rote Ringe mit `advent-1` bis `advent-4` für die einfarbigen Kerzen | ca. 50 min, 12 g, 6 Wechsel (die Schrift liegt auf Höhe des Rings) |

| 13 Kranz flach (0,2 mm) | Alternative zu Platte 1: Linien 1,6 statt 2,4 mm, Commit-Punkte 2,4 statt 3,6 mm hoch, Schichthöhe 0,2 mm | ca. 4,5 h, 147 g, 25 Wechsel |
| 14 Kabelkanal-Abdeckung | vier Bögen, die von unten in den Kabelkanal geklemmt werden | ca. 40 min, 14 g, einfarbig |

Für den Kranz entweder Platte 1 oder 13: Jede Schicht, in der Weiß, Rot und Grün nebeneinander liegen, kostet zwei
Wechsel; Platte 13 hat davon 12 statt 30. Für die Kerzen entweder Platte 2 oder 5 (Tag in der Wand, viele Farbwechsel) oder Platte 10 oder 11 und dazu
Platte 12 (Kerze einfarbig, Tag als Ring). Zusammen ca. 3,8 statt 4,7 h.

Jedes Teil hat sein Filament, der Reinigungsturm steht schon an einer freien Stelle (Platte 1 in der Ringmitte):

| Filament | Farbe | Teile |
|---|---|---|
| 1 | graphit | Basis, Deckel Elektronikfach, Kabelkanal-Abdeckung |
| 2 | weiß | main-Linie, Sockel, Schrift auf dem Ring, Kerzen, „HEAD“, Schneeflocken, Geschenk-Sockel, RJ45-Stecker |
| 3 | rot | Branches `feat/lebkuchen` und `hotfix/punsch`, Tags auf den Kerzen bzw. Tag-Ringe, Mitte der Schneeflocken, rote Kugeln |
| 4 | grün | Branches `fix/lametta` und `chore/kekse`, HEAD-Ring, Äste und Commits der Schneeflocken, Reisig-Ring, grüne Kugeln |
| 5 | PETG transparent | Flammen |

Einstellungen: Bambu Lab A1, 0,4-mm-Düse, „0.12mm Fine“, Filament 1–4 PLA (Vorlage `cad/bambu/a1_project_settings.json`),
Filament 5 „Bambu PETG Translucent @BBL A1“ (`cad/bambu/petg_translucent_a1.json`, aus dem Systemprofil erzeugt mit
`node cad/bambu/extract-filament.mjs`). Die AMS-lite hat nur vier Plätze: Für Platte 9 die PETG-Rolle in einen
beliebigen Slot legen und beim Drucken Filament 5 diesem Slot zuordnen. Nach dem Öffnen die Filamente mit dem AMS
abgleichen. Eine gröbere Schichthöhe spart Zeit (Platte 13 hat 0,2 mm als Objekteinstellung); danach prüfen, ob der Reinigungsturm noch frei steht.

Nach Änderungen an den STLs neu erzeugen: `node cad/make-3mf.mjs` (Node 22+). Geprüft mit der Kommandozeile von
Bambu Studio 2.09: alle vierzehn Platten ohne Konflikte gesliced, Platte 9 mit PETG-Temperaturen (245 °C, Bett 70 °C).

### Andere Slicer

Die Quellen liegen in `cad/` (OpenSCAD, Maße zentral in `params.scad`), fertige STLs in `cad/stl/`, je Farbe eine
Datei mit gemeinsamem Nullpunkt. Die Dateien eines Teils zusammen laden, „als ein Objekt mit mehreren Teilen“
bestätigen und jedem Teil seine Farbe zuweisen.

| Teil | Dateien (Farbe) | Ausrichtung, Einstellungen |
|---|---|---|
| Basis flach (Alternative) | `wreath_plate` (graphit), `wreath_flat_white`, `wreath_flat_red`, `wreath_flat_green` | wie unten, Relief niedriger; mit 0,2 mm Schichthöhe drucken |
| Basis, Ø 210 mm | `wreath_plate` (graphit), `wreath_white` (weiß), `wreath_red` (rot), `wreath_green` (grün) | wie sie liegt; Kabelkanal und Elektronikfach zeigen zum Bett und werden überbrückt, keine Stützen. In jedem Sockel halten sechs Klemmrippen die Kerze; sitzt sie zu locker oder zu fest, `rib_interference` in `wreath.scad` ändern |
| Kerze 1–4 | `candle_N_body` (weiß/natur), `candle_N_label` (rot) | stehend, 4 Wände, 0 % Füllung, ohne Stützen (Trichter oben hat 45°) |
| Kerze 1–4 mit Wachstropfen (Alternative) | `candle_N_drips_body` (weiß), `candle_N_label` (rot) | wie die glatte Kerze; die Tropfen stehen ca. 1 mm vor und brauchen keine Stützen |
| Kerze einfarbig (Alternative) | `candle_plain` bzw. `candle_N_drips_plain` (weiß) | wie oben, ohne Tag in der Wand; dazu ein Tag-Ring |
| Tag-Ring 1–4 | `tag_N_body` (rot), `tag_N_text` (weiß) | flach, ohne Stützen. Ein Ring mit dem Außendurchmesser des Sockelkragens und einem flachen Git-Label, `advent-N` steht 0,6 mm erhaben darauf. Ein Farbwechsel für alle vier |
| Flamme, 4× | `flame` (PETG transparent) | auf dem Zapfen stehend, 100 % Füllung. Vier Klemmrippen am Zapfen halten sie im Docht-Ring der Kerze; sitzt sie zu locker oder zu fest, `rib_interference` in `flame.scad` ändern |
| HEAD-Ring | `head_body` (grün), `head_text` (weiß) | flach, Aussparung nach unten, ohne Stützen. Die Aussparung sitzt auf dem Sockelkragen, der Ring hält durch sein Gewicht |
| HEAD-Ring liegend (Alternative) | `head_flat_body` (grün), `head_flat_text` (weiß) | wie oben; das Fähnchen ist ein flacher Block bündig mit der Ringoberkante, „HEAD“ steht 0,6 mm erhaben darauf und wird von oben gelesen. Nur ein Farbwechsel |
| Kabelkanal-Abdeckung, 4× | `channel_cover` (graphit) | flach, Stege nach oben. Zwei Stege klemmen jeden Bogen im Kanal; zu locker oder zu fest: `rail_clearance` in `channel_cover.scad` ändern. Am Elektronikfach bleibt Platz für dessen Deckel. Steht gleich hoch wie der Deckel, der Kranz liegt also eben auf |
| Deckel Elektronikfach | `pocket_lid` (graphit) | flach; liegt im Projekt auf Platte 1 neben dem Ring |
| Reisig-Ring, Ø 240 mm | `greenery` (grün) | wie er liegt, Flansch auf dem Bett, ohne Stützen |
| Schleifen-Lehre | `bow_jig` (beliebig) | flach; liegt im Projekt auf Platte 4 in der Ringmitte |
| Lametta-Wickeldorn | `lametta_mandrel` (beliebig) | stehend auf dem Flansch; liegt im Projekt auf Platte 4 in der Ringmitte |
| RJ45-Kugel, Ø 32 mm | `ornament_ball` (rot oder grün), `ornament_plug` (weiß) | stehend; unten Kegel mit 45° und kleinem Fuß, ohne Stützen |
| Geschenk-Sockel, 6× | `keycap_gift` (beliebig, liegt unter der Tastenkappe) | flach, Steg nach oben; im Projekt auf Platte 3 |
| Schneeflocke, je 2× | `snowflake_V_body` (weiß), `snowflake_V_red` (rot), `snowflake_V_green` (grün, nicht bei hex) | flach, 2 mm, ohne Stützen |

Der Reisig-Ring (`cad/greenery.scad`) wird von oben über die Basis geschoben, ein 6 mm breiter Flansch liegt unter
ihr (der Kranz steht dadurch 1,2 mm höher). Beim Elektronikfach hat er eine Lücke für den USB-C-Stecker. In den 72
schrägen Löchern (2,4 mm, zwei Reihen) stecken Büschel aus Netzwerkkabel:

- Verlegekabel (Cat 6/7) nehmen, die Adern sind massiv und bleiben gebogen. Patchkabel ist Litze und hängt schlaff.
- Je Büschel zwei grüne Adern (grün, grün-weiß) mit Isolierung, je ca. 8 cm, in der Mitte falten und am Knick
  verdrillen. Den Knick ins Loch stecken, die vier Enden auffächern und leicht biegen.
- 72 Büschel brauchen ca. 11,5 m Ader, also das grüne Paar aus ca. 6 m Kabel. Weniger geht auch, oder
  `per_row`/`rows` in `greenery.scad` ändern. Sitzt ein Stiel zu locker oder zu fest, `hole_d` anpassen.
- Die übrigen Adern: orange als Schleife, blau und braun als Lametta-Spirale um die Kerzen (beides unten).

Die Lametta-Spirale aus dem blauen und dem braunen Paar entsteht auf dem Wickeldorn (`cad/lametta_mandrel.scad`):

1. Je eine blaue und eine braune Ader, ca. 25 cm pro Kerze, von unten durch die zwei Löcher im Flansch stecken
   und in die beiden Rillen legen.
2. Beide Adern gleichzeitig in ihren Rillen nach oben wickeln: Das gibt eine Zuckerstangen-Spirale mit
   abwechselnd blauen und braunen Streifen im Abstand von 12 mm.
3. Abschneiden, oben vom Dorn ziehen und die Kerze von oben hineinschieben, über dem Tag `advent-n`. Der Dorn
   hat 36 mm, die Kerze 40 mm - das Kupfer federt etwas zurück, die Spirale sitzt dann fest.

Bei den Kerzen mit Wachstropfen läuft die Spirale über die Tropfen, dort lieber nur ein, zwei Windungen unter
den Tropfen. Der dünne Stift oben am Dorn (6 mm) ist für lose Locken: Ader eng darauf wickeln, abziehen,
auseinanderziehen und als Lametta ins Reisig hängen.

Die Schleife aus dem orangen Paar wird auf der Schleifen-Lehre (`cad/bow_jig.scad`) gebogen und sitzt über der
USB-Lücke des Reisig-Rings:

1. Orange und orange-weiße Ader, je ca. 30 cm, zu einer Kordel verdrillen (ein Ende in den Akkuschrauber, das
   andere festhalten).
2. Die Mitte der Kordel zwischen die beiden mittleren Stifte legen, um den rechten Pfosten zurück zur Mitte, um
   den linken Pfosten zurück zur Mitte, die Enden an den Stiften entlang nach unten.
3. Eine dritte Ader (ca. 12 cm, z. B. orange-weiß aus einem zweiten Kabel oder weiß) durch den Schlitz unter
   der Mitte führen und viermal fest um die Kreuzung wickeln.
4. Schleife abnehmen. Die beiden Enden der Wickelader in die zwei Löcher rechts und links der USB-Lücke stecken
   (1,5 mm, oben auf dem Ring).

Die RJ45-Kugeln (`cad/ornament.scad`) tragen statt der Metallkappe einen RJ45-Stecker in Originalgröße mit Rastnase,
Kontaktschlitzen und Knickschutz. In den Knickschutz passt ein Stück echtes Netzwerkkabel (6,4 mm, `cable_d` an das
eigene Kabel anpassen, einkleben); oder eine Ader durch das Querloch fädeln und zum Haken biegen.

Aus alten Tastenkappen (Cherry-MX-Steg) werden Geschenke: Die Kappe wird auf den Steg des Sockels
(`cad/keycap_gift.scad`) gesteckt, das Geschenkband sind Adern aus dem Netzwerkkabel:

1. Zwei Adern, je ca. 20 cm, über Kreuz über die Kappe legen, an den vier Seiten nach unten, durch die Kerben an
   den Kanten in die Rillen unter dem Sockel.
2. Die vier Enden unter dem Sockel in der Mitte verdrillen; zwei kurz abschneiden, die anderen beiden verdrillt
   als Stiel in ein Loch des Reisig-Rings stecken.
3. Schleife: ein Stück Ader (6 cm) zu einer kleinen Acht biegen und oben unter die Kreuzung klemmen.

Das Band hält die Kappe auch dann, wenn ihr Steg-Sitz nicht klemmt. Sitzt die Kappe zu locker oder zu fest,
`stem_w` in 0,05-mm-Schritten ändern; liegt der Rand nicht auf, `stem_lift` erhöhen. Für 2u-Kappen
`size_u = 2` (der Steg bleibt mittig).

Die Schneeflocken (`cad/snowflake.scad`, Ø ca. 55 mm) gibt es in drei Varianten:

- `hex`: klassische Flocke, in der Mitte `0x2744`, der Unicode-Codepoint von ❄
- `code`: Äste aus `>`-Pfeilen, in der Mitte `{*}`
- `git`: jeder Ast ein kleiner Git-Graph mit Commits und einem Branch, der abzweigt und wieder zusammenführt

Die Öse an einer Spitze nimmt eine Kupferader aus Netzwerkkabel auf: zum Aufhängen oder zum Einstecken ins Reisig.

Die Branch-Namen stehen in `cad/wreath.scad` (`branches`, `main_labels`) und lassen sich frei ändern, etwa auf
echte Branches des Teams. Alle STLs neu erzeugen ohne lokale Installation (Git Bash, dauert ca. 5 Minuten):

```
MSYS_NO_PATHCONV=1 docker run --rm -v "$(pwd -W)/cad:/cad" -w /cad openscad/openscad:2021.01 sh export.sh
```

`cad/assembly.scad` zeigt den fertigen Kranz aus den STLs (nur Vorschau, `docs/preview.png`).

Montage: LED-Platine von unten mittig unter das Loch im Trichter kleben (Heißkleber), Flamme von oben einstecken,
Kerze so in den Sockel stecken, dass ihr Tag nach außen zeigt. Bei den einfarbigen Kerzen vorher den Tag-Ring von
unten über die Kerze schieben (von oben passt er nicht über die Tropfen); er liegt auf dem Sockelkragen, das
Fähnchen zeigt nach außen. Am Sonntag den HEAD-Ring über die Kerze heben und über die neu brennende auf den
Sockelkragen setzen, bei den einfarbigen Kerzen auf ihren Tag-Ring (`git checkout advent-2` …).

## Firmware

PlatformIO, Arduino-Framework. In VS Code mit der PlatformIO-Erweiterung oder ohne Installation per Docker:

```
cd firmware
MSYS_NO_PATHCONV=1 docker run --rm -v "$(pwd -W):/work" -v adventkranz-pio:/root/.platformio -w /work \
  python:3.12.8-bookworm sh -c 'pip install -q platformio==6.1.16; pio test -e native; pio run -e esp32c3'
```

Flashen geht aus Docker unter Windows nicht direkt (USB). Entweder PlatformIO in VS Code (`Upload`), oder die
gebaute Datei `firmware/.pio/build/esp32c3/firmware.bin` mit dem Web-Flasher (z. B. ESP Web Tools / esptool-js im
Browser) auf Adresse `0x10000` schreiben. Beim ersten Mal das komplette Image mit Bootloader per PlatformIO flashen.

| Umgebung | Zweck |
|---|---|
| `esp32c3` | echte Hardware |
| `sim` | Wokwi-Simulator, festes Datum (`ADVENT_FAKE_DATE`), immer „Bürozeit“ |
| `native` | Unit-Tests der Logik auf dem PC |
| `ledtest` | Löttest der LED-Kette ohne WLAN: der Selbsttest (siehe unten) in Endlosschleife, eine Sekunde je Schritt |

### Selbsttest

Nach jedem Einschalten spielt der Kranz einen kurzen LED-Test ab (alle Kerzen rot, grün, blau, warmweiß, dann jede
Kerze einzeln orange; zusammen etwa 3 s), bevor die Kerzen anzünden. Fehlt eine Farbe, liegt es an einer LED oder
ihrer Lötstelle; bleiben die Kerzen ab einer Stelle dunkel, an der Datenleitung davor. Auslösen lässt er sich auch
mit der Zeile `TEST` an der seriellen Schnittstelle oder mit der Taste „LED-Test“ in Home Assistant.

### Konfiguration

`firmware/include/config.example.h` nach `firmware/include/config.h` kopieren und ausfüllen. `config.h` ist in
`.gitignore` und kommt nie ins Repo. Ohne `config.h` baut die Firmware mit den Beispielwerten (für den Simulator).

- `WIFI_SSID`, `WIFI_PASSWORD`: Gast- bzw. IoT-WLAN (gilt, bis auf der Einrichtungsseite ein anderes gespeichert wird)
- `SETUP_AP_NAME`, `SETUP_AP_PASSWORD`: Einrichtungs-WLAN, siehe [WLAN ändern](#wlan-ändern). Passwort mindestens 8
  Zeichen, leer = kein Einrichtungs-WLAN. Ältere `config.h` ohne diese Einträge bauen weiter (dann ohne).
- `OFFICE_START_MINUTE`, `OFFICE_END_MINUTE`, `OFFICE_WEEKENDS`: Bürozeiten
- `MQTT_URI`, `MQTT_USERNAME`, `MQTT_PASSWORD`, `MQTT_ROOT_CA`: Home Assistant, siehe unten. Leere `MQTT_URI`
  schaltet MQTT ab. Ältere `config.h` ohne diese Einträge bauen weiter (dann ohne MQTT).

Zugangsdaten (WLAN, MQTT-Adresse, -Benutzer, -Passwort, Passwort des Einrichtungs-WLANs) übernimmt der Kranz beim
ersten Start aus der `config.h` in den Flash (Preferences `device` bzw. `wifi`) und nimmt sie danach nur noch von dort.
Deshalb kann eine Firmware aus dem öffentlichen Release (gebaut ohne `config.h`) sie nicht überschreiben, und ein Wert
aus einer neuen `config.h` gilt erst, wenn er im Flash fehlt. Ändern per USB, an der seriellen Schnittstelle:

| Zeile | Wirkung |
|---|---|
| `SHOW` | gespeicherte Zugangsdaten anzeigen (Passwörter nur als „gesetzt“/„leer“) |
| `SET MQTT_URI <wert>`, `SET MQTT_USER <wert>`, `SET MQTT_PASS <wert>`, `SET AP_PASS <wert>` | Wert speichern, ohne Wert löschen; gilt nach `RESTART` |
| `RESTART` | neu starten |
| `WIFI:FORGET` | gespeichertes WLAN vergessen, siehe [WLAN ändern](#wlan-ändern) |
| `TEST` | Selbsttest |
| `OTA:CHECK`, `OTA:INSTALL` | nach einem Update suchen bzw. das gefundene installieren |
| `OTA:URL <adresse>` | Update aus einem eigenen Manifest installieren (zum Testen), `firmware.bin` liegt daneben |

Das Zertifikat des MQTT-Brokers (`MQTT_ROOT_CA`) bleibt in der Firmware: Die Release-Firmware kennt die Wurzeln von
Let's Encrypt (`include/letsencrypt_roots.h`). Ein Broker mit einem anderen Zertifikat braucht eine selbst gebaute Firmware.

### WLAN ändern

Ohne Flashen: Findet der Kranz sein WLAN zwei Minuten lang nicht, öffnet er ein eigenes WLAN
**„Adventkranz-Einrichtung“** (WPA2, Passwort `SETUP_AP_PASSWORD` aus der `config.h`, nicht im Repo). Mit dem Handy
verbinden, die Einrichtungsseite öffnet sich von selbst (sonst `http://192.168.4.1`): WLAN-Name und Passwort eintragen,
"Speichern und verbinden". Der Kranz speichert das Netz im Flash (Preferences `wifi`), startet neu und verbindet sich.
Klappt das nicht, kommt das Einrichtungs-WLAN nach zwei Minuten wieder.

- Die Seite zeigt die Netze in Reichweite (antippen setzt den Namen ein). "Gespeichertes Netz vergessen" nimmt wieder das
  WLAN aus der Firmware; per USB geht das mit der Zeile `WIFI:FORGET` an die serielle Schnittstelle.
- Während das Einrichtungs-WLAN offen ist, probiert der Kranz alle fünf Minuten das alte Netz (nicht, solange jemand mit
  dem Einrichtungs-WLAN verbunden ist; während des Versuchs ist das Einrichtungs-WLAN ein paar Sekunden weg). Ist es wieder da, schließt er das Einrichtungs-WLAN nach zehn Sekunden.
- Die Kerzen leuchten dabei weiter wie eingestellt (Uhr und Einstellungen bleiben, Home Assistant ist bis dahin offline).
- Flashen setzt das gespeicherte Netz nicht zurück. Ein anderes WLAN in der `config.h` gilt also erst nach
  "Gespeichertes Netz vergessen" bzw. `WIFI:FORGET`.
- Achtung: Das Öffnen der seriellen Schnittstelle startet den ESP32-C3 neu (außer DTR/RTS bleiben aus).

### Home Assistant

Der Kranz verbindet sich mit einem MQTT-Broker (z. B. dem Mosquitto-Add-on) und legt seine Entitäten per MQTT
Discovery selbst an, als Gerät „Adventkranz“:

| Entität | Art | Wirkung |
|---|---|---|
| `light.adventkranz` | Licht mit Helligkeit und Farbe (RGB) | ganzer Kranz an/aus, Helligkeit (skaliert in `LED_MAX_BRIGHTNESS`), Farbe der Flammen (das Flackern bleibt, gedimmt etwas wärmer); Effekt **Kerzenlicht** = natürliche Flamme. Unter Kerzenlicht meldet der Kranz die Flammenfarbe (255, 150, 40); die zuletzt gewählte Farbe bleibt im Flash. Weitere Effekte siehe [Effekte](#effekte); eine Farbe oder Kerzenlicht beendet einen Effekt |
| `light.adventkranz_kerze_1` … `_4` | Licht | eine Kerze an/aus |
| `switch.adventkranz_automatik` | Schalter | Kerzen folgen dem Adventkalender |
| `switch.adventkranz_buerozeiten` | Schalter | außerhalb der Bürozeiten ausblenden |
| `binary_sensor.adventkranz_leuchtet` | Sensor | „Leuchtet gerade“: ob der Kranz jetzt sichtbar leuchtet. `light.adventkranz` bleibt außerhalb der Bürozeiten an, dieser Sensor geht aus; ebenso ohne brennende Kerze (vor dem ersten Advent, nur die ausgeblasene qualmt) |
| `switch.adventkranz_ausgeblasen` | Schalter | die zuletzt angezündete Kerze ist aus und qualmt, aus = sie zündet neu |
| `button.adventkranz_aufflackern` | Taste | die brennenden Kerzen flackern kurz auf wie frisch angezündet |
| `text.adventkranz_morsetext` | Text | was der Effekt Morse sendet (höchstens 32 Zeichen: Buchstaben, Ziffern, `.,?/-`); der Kranz speichert ihn in Großbuchstaben, Umlaute als AE/OE/UE, ß als SS. Standard „FROHE WEIHNACHTEN“ |
| `button.adventkranz_led_test` | Taste (Diagnose) | Selbsttest |
| `sensor.adventkranz_kerzen_laut_kalender` | Sensor (Diagnose) | wie viele Kerzen laut Kalender brennen (0–4) |
| `sensor.adventkranz_wlan_signal` | Sensor (Diagnose) | WLAN-Signal in dBm, jede Minute |
| `update.adventkranz_firmware` | Update (Konfiguration) | installierte und neueste Firmware, „Installieren“ spielt das Update ein, siehe [Firmware-Update](#firmware-update) |
| `button.adventkranz_nach_update_suchen` | Taste (Konfiguration) | sofort nach einem Update suchen (sonst alle 6 Stunden) |

### Effekte

Auswählbar am Licht `light.adventkranz` (Reihenfolge wie in Home Assistant). „Brennende“ heißt: nur die Kerzen, die
gerade brennen (Kalender oder von Hand); „alle vier“: solange der Kranz an ist, egal was der Kalender sagt.

| Effekt | Kerzen | Wirkung |
|---|---|---|
| Unruhig | brennende | Flammen wie im Luftzug |
| Ersticken | brennende | kleine, gedämpfte Flammen |
| Atmen | brennende | wird alle 4 s langsam hell und dunkel, in der gewählten Farbe |
| Lagerfeuer | brennende | tiefes Rot-Orange mit Funkenflug |
| Herzschlag | brennende | rot, 60 Schläge pro Minute |
| Glühwürmchen | brennende | dunkel, ab und zu glimmt eine Kerze gelbgrün |
| Christbaum | brennende | funkelt in Rot, Grün und Gold, ab und zu ein weißer Funke |
| Gewitter | brennende | dunkles Sturmblau, ab und zu Blitze, manchmal doppelt |
| Sonnenaufgang | brennende | ab dem Einschalten des Effekts in 10 Minuten von Dunkelrot zu warmem Weiß, dann bleibt es so |
| Sternschnuppe | brennende + alle vier | ruhiges Kerzenlicht, selten huscht ein weißblauer Streifen über alle vier Kerzen |
| Disco | brennende | Farbkreis im Takt, jede Kerze versetzt |
| Feuerwerk | alle vier | eine Rakete steigt auf einer Kerze auf, zerplatzt weiß und zerfällt in bunte Funken auf den Nachbarkerzen |
| Neonröhre | brennende | flackert beim Einschalten wie eine alte Röhre, dann ruhig pink (oder in der vorher gewählten Farbe) |
| Lauflicht | alle vier | ein warmweißer Punkt läuft im Kreis und zieht einen Schweif |
| Pong | alle vier | ein Ball springt zwischen Kerze 1 und 4, die Endkerzen sind die Schläger und blitzen beim Treffer |
| Matrix | brennende | schwaches Grün, grüne Tropfen fallen und verblassen |
| Wackelkontakt | brennende | eine brennende Kerze (wechselt alle 20 s) setzt immer wieder aus, ab und zu surrt sie länger |
| Morse | brennende | alle Kerzen morsen gemeinsam den Morsetext |
| Ampel | Kerzen 1–3 | Rot, Rot-Gelb, Grün, Grünblinken, Gelb; Kerze 4 bleibt dunkel |
| Pomodoro | alle vier | ab dem Einschalten des Effekts 25 Minuten Fokus, die Kerzen gehen von 4 bis 1 nacheinander aus, dann 5 Minuten grünes Atmen als Pause, danach von vorn |
| Rotes Kreuz | alle vier | Kerzen 1 und 3 rot, 2 und 4 weiß, alle 2 s weich getauscht |
| Alarmierung | alle vier | gelb, dreimal kurz und Pause wie ein Piepser |
| Einsatz | alle vier | blaue Doppelblitze, Kerzen 1–2 und 3–4 im Wechsel |
| Vorbeifahrt | alle vier | ein Einsatzfahrzeug kommt bei Kerze 1 herein, blitzt vorbei und fährt bei Kerze 4 hinaus, dann Pause |
| Drehspiegel | alle vier | ein blauer Lichtkegel dreht sich wie bei einem alten Drehlicht |
| Blitzer | alle vier | blaue Dreifachblitze links und rechts im Wechsel, dazwischen weiß |
| Rot-Blau | alle vier | Kerzen 1 und 3 rot, 2 und 4 blau, im Wechsel geblitzt |

Neue Effekte bekommen in `control.h` die nächste Nummer (die Nummer steht im Flash, also nie umnummerieren) und einen
Platz in `kEffects`. Eine Oberfläche, die nur bestimmte Effekte zulässt, muss den neuen zusätzlich freigeben.

Verhalten:

- Wie bei einem Thermostat: Wer eine einzelne Kerze schaltet, schaltet die Automatik ab. Das aktuelle Bild bleibt
  dabei stehen, und die anderen Kerzen ändern sich nicht. Automatik wieder an → die Kerzen folgen wieder dem Kalender.
  Eine Kerze einschalten schaltet auch den Kranz ein, dann brennt nur diese Kerze.
- Bürozeiten aus → der Kranz brennt rund um die Uhr. Ohne Uhrzeit (NTP noch nicht erreicht) brennen von Hand
  geschaltete Kerzen trotzdem.
- Die Einstellungen liegen im Flash (Preferences, zwei Sekunden nach der letzten Änderung geschrieben) und
  überstehen einen Neustart.
- Verfügbarkeit über `adventkranz/status` (`online`/`offline` per Last Will). Nach einem Neustart von Home
  Assistant (`homeassistant/status` = `online`) schickt der Kranz Discovery und alle Zustände neu.

Verbindung:

- `MQTT_URI`: `mqtt://host:1883` im selben Netz, `mqtts://host:8883` mit TLS, oder `wss://host/pfad` über Port 443.
  `wss://` kommt auch aus Netzen heraus, die nur HTTPS nach außen lassen (Gast-WLAN im Büro); dafür muss ein
  Reverse-Proxy den Pfad auf den WebSocket-Port des Brokers weiterleiten.
- Bei `mqtts://` und `wss://` prüft die Firmware das Zertifikat immer und verbindet sich ohne `MQTT_ROOT_CA` nicht.
  Vorbelegt sind die Wurzeln von Let's Encrypt (`include/letsencrypt_roots.h`, ISRG Root X1, X2, YR, YE) - das
  reicht für jeden Host mit Let's-Encrypt-Zertifikat. Für eine andere CA deren Root-Zertifikat als PEM eintragen.
- Eigenen MQTT-Benutzer nur für den Kranz anlegen (Client-ID `adventkranz`) und ihn per ACL auf seine Topics
  begrenzen:

```
user adventkranz
topic readwrite adventkranz/#
topic write homeassistant/+/adventkranz/+/config
topic read homeassistant/status
```

- **Achtung beim Mosquitto-Add-on von Home Assistant:** Dort wirkt keine ACL (das Auth-Plugin des Add-ons macht jeden
  Benutzer zum Superuser), und es nimmt auch alle Home-Assistant-Konten ohne 2FA an. Den Broker des Add-ons deshalb nie
  ins Internet stellen, sondern einen eigenen kleinen Mosquitto mit der ACL oben davorsetzen, der per Bridge nur diese
  Topics weiterreicht, nach Richtung getrennt:

```
topic adventkranz/+/state out 0
topic adventkranz/status out 0
topic homeassistant/+/adventkranz/+/config out 0
topic adventkranz/+/set in 0
topic adventkranz/selbsttest/press in 0
topic homeassistant/status in 0
```

Im seriellen Monitor stehen Verbindung und Fehler mit `[mqtt]` davor (z. B. „connection refused - check user and
password“).

### Firmware-Update

Der Kranz holt neue Firmware selbst aus den [GitHub-Releases](../../releases) dieses Repos: alle 6 Stunden (und eine
Minute nach dem WLAN-Start) liest er `releases/latest/download/manifest.json`. Ist die Version dort neuer, zeigt Home
Assistant das Update an; installiert wird erst auf „Installieren“ (bzw. `OTA:INSTALL` per USB).

- Die Firmware lädt `firmware.bin` des Releases in die zweite App-Partition und prüft vor dem Umschalten Größe und
  Signatur (ECDSA P-256 über SHA-256, öffentlicher Schlüssel in `include/firmware_key.h`). Passt etwas nicht, bleibt
  die alte Firmware, Home Assistant zeigt den Fehler.
- Nach dem Neustart läuft die neue Firmware auf Probe: Erreicht sie innerhalb von 5 Minuten den MQTT-Broker, gilt sie
  als gut, sonst startet der Kranz wieder mit der alten (`[ota]` im seriellen Monitor).
- Verbindungen nur über HTTPS mit Prüfung des Zertifikats (Wurzeln von GitHub in `include/github_roots.h`, für die
  Downloads Let's Encrypt).

Neues Release:

```
git tag -a v1.2.0 -m "Kurze Beschreibung, erscheint in Home Assistant"
git push origin v1.2.0
```

Der Workflow `.github/workflows/firmware.yml` testet, baut mit der Version aus dem Tag (Format `v<a>.<b>.<c>`),
signiert mit dem Secret `FIRMWARE_SIGNING_KEY`, prüft die Signatur gegen `include/firmware_key.h` und legt das Release
mit `firmware.bin` und `manifest.json` an. Lokale Builds melden die Version `0.0.0` (in Home Assistant „lokal“) und
bieten deshalb jedes Release als Update an.

Den privaten Schlüssel gibt es nur als Secret und als Sicherung beim Besitzer, nie im Repo. Neuer Schlüssel: Paar
erzeugen (`openssl ecparam -name prime256v1 -genkey -noout -out key.pem`, `openssl ec -in key.pem -pubout`), den
öffentlichen Teil in `firmware_key.h` eintragen, einmal per USB flashen, dann das Secret ersetzen.

### Simulator

Mit der Wokwi-Erweiterung für VS Code: `pio run -e sim`, dann im Ordner `firmware` „Wokwi: Start Simulator“
(`wokwi.toml`, `diagram.json`). Im seriellen Monitor startet `TEST` den Selbsttest. Das Datum steht in
`platformio.ini` (`ADVENT_FAKE_DATE`, Format JJJJMMTT).

## Lizenz

- Firmware und alles außerhalb von `cad/` und `docs/`: [MIT](LICENSE).
- 3D-Druckteile in `cad/` (Modelle, STL/3MF und deren Skripte) und die Bilder in `docs/`:
  [CC BY-NC 4.0](cad/LICENSE) - nachbauen und verändern ja, mit Namensnennung, aber nicht verkaufen.
