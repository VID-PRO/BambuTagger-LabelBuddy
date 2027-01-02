<p align="center">
  <img src="Logo/klein.png" alt="BambuTagger" width="220">
</p>

<h1 align="center">BambuTagger-LabelBuddy</h1>

<p align="center">
  <strong>Brother QL-600 (network / TCP 9100) → Bluetooth label printer bridge</strong><br>
  M5Stack Atom Lite (ESP32-PICO-D4) oder ESP32-S3 SuperMini · WLAN + Bluetooth · QL-600-Emulation · CT221B (BLE/TSPL) · Bixolon SPP-R200II (SPP/ESC-POS, nur Atom Lite) · GitHub-OTA · Web-UI
</p>

<p align="center">
  <a href="https://www.bambutagger.de"><img alt="BambuTagger" src="https://img.shields.io/badge/BambuTagger-Project-00C64D?style=flat-square"></a>
  <img alt="Platform" src="https://img.shields.io/badge/Platform-ESP32--PICO--D4%20%2F%20ESP32--S3-2D2D2D?style=flat-square">
  <img alt="Framework" src="https://img.shields.io/badge/Framework-Arduino-00979D?style=flat-square">
  <img alt="Web UI" src="https://img.shields.io/badge/Web_UI-Embedded%20HTML%2FCSS%2FJS-61DAFB?style=flat-square">
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/License-AGPL--3.0-blue?style=flat-square"></a>
  <a href="https://ko-fi.com/bambutagger"><img alt="Ko-fi" src="https://img.shields.io/badge/Ko--fi-Support-FF5E5B?style=flat-square&logo=ko-fi&logoColor=white"></a>
</p>

<p align="center">
  <a href="docs/screenshots/mockup.png"><img src="docs/screenshots/mockup.png" alt="BambuTagger-LabelBuddy Mockup: 3D-gedrucktes kompaktes Gehäuse mit BambuTagger-Logo und LabelBuddy-Schriftzug" width="760"></a><br>
  <sub><b>Mockup</b> — 3D-gedrucktes LabelBuddy-Gehäuse mit geprägtem BambuTagger-Logo und LabelBuddy-Schriftzug.</sub>
</p>

[English](README.md) | **Deutsch**

> [!NOTE]
> Unabhängiges Community-Projekt – kein offizielles Produkt von Brother, Clabel, M5Stack oder Bambu Lab. Nur in einem vertrauenswürdigen LAN betreiben.

---

## Screenshots

<table>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/ql.png"><img src="docs/screenshots/ql.png" alt="QL-600 page with the virtual Brother QL-600 tape reported to BambuTagger" width="380"></a><br>
      <sub><b>QL-600</b> – virtuelles Brother-Band, das an BambuTagger/Bambuddy gemeldet wird</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/printer.png"><img src="docs/screenshots/printer.png" alt="Bluetooth printer page with target selection, label settings, alignment and Bluetooth" width="380"></a><br>
      <sub><b>Bluetooth-Drucker</b> – Zielgerät (CT221B/Bixolon), Etikett, Ausrichtung, Einpassung und Verbindung</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/network.png"><img src="docs/screenshots/network.png" alt="Network page with WiFi status, scan and hostname settings" width="380"></a><br>
      <sub><b>Netzwerk</b> – WLAN-Status, Hotspot, Scan und Hostname</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/firmware.png"><img src="docs/screenshots/firmware.png" alt="Firmware page with system info, memory usage and GitHub one-click OTA" width="380"></a><br>
      <sub><b>Firmware &amp; OTA</b> – Gerät/Version, RAM-/Flash-Auslastung und GitHub-Ein-Klick-Update</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/guide.png"><img src="docs/screenshots/guide.png" alt="Guide page with BambuTagger setup steps, media table and tips" width="380"></a><br>
      <sub><b>Anleitung</b> – Einrichtung in BambuTagger/Bambuddy, Bandtabelle, Tipps und LED-/Tastenerklärung</sub>
    </td>
    <td align="center" width="50%"></td>
  </tr>
</table>

Die Screenshots stammen aus der echten Weboberfläche auf einem M5Stack Atom Lite (CT221B-R2RF und Bixolon SPP-R200II).

---

## Quick Start

### 1. Firmware flashen

```bash
pip install platformio
# M5Stack Atom Lite (BLE + Bluetooth Classic)
pio run -e atom -t upload --upload-port COM5
# ESP32-S3 SuperMini (nur BLE, nur CT221B)
pio run -e supermini -t upload --upload-port COM5
```

Oder ein Factory-Image aus einem GitHub-Release ab Adresse `0x0` flashen: `BambuTagger-LabelBuddy.bin` für den Atom Lite (Chip `esp32`) oder `BambuTagger-LabelBuddy-S3.bin` für den ESP32-S3 SuperMini (Chip `esp32s3`) (siehe [Flashen](#flashen)).

### 2. Mit dem Gerät verbinden

Nach dem ersten Start erzeugt das Gerät das WLAN **`BambuTagger-LabelBuddy`** (Passwort **`987654321`**). Verbinde dich damit und öffne **http://192.168.4.1/** im Browser. Unter **Netzwerk** das eigene 2,4-GHz-WLAN auswählen, speichern und neu starten.

### 3. Drucker einrichten

Auf der Seite **QL-600** das virtuelle QL-Band wählen (Standard: **50 mm Endlosband**). Auf der Seite **Bluetooth-Drucker** dann das **Zielgerät** wählen:

* **Clabel CT221B** (Bluetooth LE / TSPL): Etikett (z. B. 50 × 30 mm, Druckbreite 48 mm) einstellen. Das Gerät sucht automatisch per Bluetooth LE nach dem CT221B (`CT221B` im Namen).
* **Bixolon SPP-R200II** (Bluetooth Classic SPP / ESC/POS, **nur M5Stack Atom Lite** – der ESP32-S3 hat kein Bluetooth Classic): Bluetooth-Adresse eintragen (Selbsttest des Druckers oder Gerätesuche in der Weboberfläche), PIN (Standard `0000`) und Papierart wählen (Label-Modus mit Gap/Schwarzmarken oder Receipt-Modus für 58-mm-Endlospapier). Nach dem ersten Label-Verbinden einmal **Label kalibrieren** drücken (der Drucker zieht dabei 3 Etiketten ein).

Nach dem Speichern startet das Gerät neu und initialisiert nur den Funkstack des gewählten Zielgeräts (NimBLE **oder** Bluetooth Classic). Auf dem ESP32-S3 SuperMini ist nur das Zielgerät CT221B (NimBLE/BLE) verfügbar; die Weboberfläche blendet die Bixolon-Option aus. Der Status erscheint in der Live-Status-Leiste.

### 4. BambuTagger / Bambuddy einrichten

**Einstellungen → Filament → Label printer:**

- **Printer type:** Brother QL (network)
- **Address:** `bambutagger-labelbuddy.local:9100` oder `<IP-des-Geräts>:9100`
- **Model:** QL-600
- **Loaded tape:** muss exakt dem virtuellen Band auf der Seite **QL-600** entsprechen

Danach **Test print** in BambuTagger/Bambuddy oder **Testetikett senden** in der Weboberfläche auslösen. Details und die Bandtabelle stehen unter [BambuTagger / Bambuddy einrichten](#bambutagger--bambuddy-einrichten).

**Projektstatus:** Auf einem M5Stack Atom Lite verifiziert mit **CT221B-R2RF** (BLE-Verbindung mit MTU 240 / 237 Byte Nutzlast, Testetikett, QL-600-Rasteraufträge mit 50-mm- und 38-mm-Band sowie 40 × 30 mm Zielmedium) und **Bixolon SPP-R200II** (Bluetooth-Classic-SPP-Verbindung, ESC/POS-Testetikett, QL-600-Rasteraufträge im Label- und Receipt-Modus mit 57-mm-Bonrolle). Das **ESP32-S3-SuperMini**-Build (`env:supermini`, nur BLE/CT221B) ist mit PlatformIO kompiliert und geprüft; eine Hardware-Verifikation steht noch aus. Host-Unit-Tests: **455 Prüfungen, 0 Fehler**.

---

## Funktionen


| Bereich | Details |
| --- | --- |
| **Brother-QL-600-Emulation** | TCP-Server auf Port 9100, 32-Byte-Statusblock (Modellcode `G` = QL-600, konfigurierbares Medium), Raster-Parser für `ESC i z`, `ESC i a`, `ESC i M`, `ESC i A`, `ESC i K`, `ESC i d`, `ESC i S`, `ESC @`, `M`, `g`, `Z`, `0C`, `1A` |
| **Komprimierung** | TIFF/PackBits (`M 02`) und unkomprimiert (`M 00`) |
| **Medien** | 12, 29, 38, 50, 54, 62 mm Endlosband sowie 29 × 90 mm (DK-11201) und 62 × 29 mm (DK-11209) |
| **Umwandlung** | 300 dpi → 203 dpi (8 Punkte/mm), Flächenfilter, seitenverhältnistreu, zentriert, **kein Hochskalieren**, max. 48 mm Druckbreite |
| **Streaming** | Nur das Ziel-Bitmap liegt im RAM (Standard 48 × 240 Byte = 11,5 kB), keine QL-Seitenpuffer – funktioniert ohne PSRAM auf dem Atom Lite |
| **Zielgeräte** | Im WebUI umschaltbar: **Clabel CT221B** (Bluetooth LE / TSPL) oder **Bixolon SPP-R200II** (Bluetooth Classic SPP / ESC/POS; **nur M5Stack Atom Lite**, der ESP32-S3 hat kein Bluetooth Classic). Umschalten erfordert einen Neustart, da NimBLE und Bluedroid Classic auf dem ESP32 nicht gleichzeitig laufen |
| **Bluetooth** | CT221B: BLE-Central (NimBLE), Microchip-Transparent-UART-Service, MTU-Verhandlung, Write ohne Response, automatischer Reconnect. Bixolon: Bluedroid-Classic-SPP-Master, Pairing-PIN, Kanal automatisch oder fest, Gerätesuche, automatischer Reconnect |
| **Bixolon-Druck** | ESC/POS-Rasterbild (`GS v 0`, 203 dpi, 384 Punkte / 48 mm), Quell-Bitmap invertiert und zentriert; Label-Modus (`BS L L`, `CR`-Vorschub, Kalibrierung `BS L A`) oder Receipt-Modus (`BS L R`, `ESC J n` Vorschub in mm) |
| **Mehrseitige Aufträge** | Jede Seite wird einzeln gedruckt und mit einem „Printing completed“-Status bestätigt |
| **Weboberfläche** | Look &amp; Feel wie beim BambuTagger-Gateway: Sidebar-Navigation (Übersicht, Drucker, Netzwerk, Firmware, Anleitung), Live-Status-Leiste, große Karten, Mint-Akzent, BambuTagger-Logo und Favicon; Captive Portal, WLAN-Scan, Zielgerät-Auswahl, Status, Testdruck, Protokoll, GitHub-OTA, Bluetooth neu verbinden/vergessen, Bixolon-Gerätesuche und Label-Kalibrierung |
| **Ausrichtung** | Automatische Korrektur des 90°-Links-Drehs von BambuTagger/Bambuddy sowie manuell 0°, 90° rechts, 90° links |
| **Einpassung** | Proportional (Seitenverhältnis, kein Hochskalieren) oder **Etikett füllen** (nutzt die volle nutzbare Breite und Höhe), mit einstellbarem Sicherheitsrand (0–5 mm) |
| **Netzwerk** | DHCP-Hostname `bambutagger-labelbuddy`, mDNS (`bambutagger-labelbuddy.local`, `_pdl-datastream._tcp`) im CT221B-Modus, Fallback-Access-Point bei fehlendem WLAN. Im Bixolon-Modus ist mDNS wegen des knappen RAMs deaktiviert (Hostname per DHCP/Router-DNS oder IP verwenden) |
| **GitHub-OTA** | Firmware-Update direkt aus dem neuesten GitHub-Release: Version prüfen, `firmware.bin` (Atom Lite) bzw. `firmware-s3.bin` (ESP32-S3 SuperMini) mit Fortschrittsanzeige laden, SHA-256 gegen `firmware.json` / `firmware-s3.json` prüfen, in den OTA-Slot schreiben und neu starten |
| **Bedienung** | RGB-LED für Status, Taste für BLE-Reconnect (kurz) und Werksreset (5 s) |

---

## Architektur

```text
 BambuTagger / Bambuddy / brother_ql
      │  TCP :9100 (Brother-QL-Rasterprotokoll, 90 Byte/Zeile, 720 Pins, 300 dpi)
      ▼
 ┌──────────────────────── M5Stack Atom Lite (ESP32) ─────────────────────────┐
 │  PrintServer-Task (Core 0)                                                 │
 │    QLStreamParser ──► QLPageConverter ──► 203-dpi-Bitmap (max. 48 × 250 mm)│
 │                              │                                             │
 │              ┌───────────────┴────────────────┐                            │
 │              ▼ (Zielgerät: CT221B)            ▼ (Zielgerät: Bixolon)        │
 │      NimBLE BLE-Central                 Bluedroid Classic SPP-Master       │
 └──────────────┬────────────────────────────────┬────────────────────────────┘
                ▼                                ▼
        Clabel CT221B                    Bixolon SPP-R200II
        Service 49535343-fe7d-4ae5-…     ESC/POS GS v 0 (203 dpi, 384 Punkte)
        TSPL BITMAP / PRINT              Label- oder Receipt-Modus
```

Das Diagramm zeigt beide Pfade des Atom Lite; im ESP32-S3-SuperMini-Build ist der Bluedroid-Classic-/Bixolon-Zweig nicht enthalten, es bleibt nur der CT221B-/NimBLE-Pfad.

### Warum kein PSRAM nötig ist

Der QL-Rasterstrom kommt zeilenweise. Der Konverter speichert nie die QL-Seite, sondern hält nur das fertige
CT221B-Bitmap (Breite × Höhe). Die QL-Zeilen werden direkt beim Empfang entzerrt, horizontal gespiegelt
zurückgerechnet, herunterskaliert und in die Zielzeilen akkumuliert. Das Standardetikett (48 × 30 mm) belegt
dafür nur **11,5 kB**.

### Koordinaten und Skalierung

* Der QL-600 hat 720 Druckpins bei 300 dpi; die nutzbare Breite steht in der Bandtabelle (z. B. 554 Punkte bei 50 mm).
* Brother spiegelt das Bild im Rasterstrom und platziert es innerhalb der 720 Pins. Der Konverter dreht das wieder um.
* Physische Größe bleibt erhalten: 300-dpi-Punkte werden mit Faktor 203,2/300 auf 203 dpi gebracht.
* Passt das Motiv nicht in die CT221B-Druckfläche, wird es **gleichmäßig verkleinert** und zentriert. Kleine Bänder
  werden **nicht** aufgeblasen, damit 12-mm-Designs nicht unscharf werden.
* Beispiel 50 mm Endlosband, 30 mm Etikettenlänge in BambuTagger → 375 × 240 Punkte auf 384 × 240, 4 Punkte Rand links/rechts.
* Beispiel 62 × 29 mm (DK-11209) auf 48 × 30 mm → 384 × 150 Punkte, 0 Punkte seitlich, 45 Punkte oben/unten.
* 62-mm-Designs werden also auf die 48-mm-Druckbreite des CT221B verkleinert; der CT221B druckt nie breiter als 48 mm.

### Ausrichtung (90°-Drehung)

BambuTagger/Bambuddy zeichnet Rollenetiketten immer im Querformat. Ist die Etikettenlänge mindestens so groß wie die
druckbare Bandbreite (z. B. 40 mm Länge auf 38-mm-Band, 50 mm auf 50-mm-Band oder DK-11201 mit 90 mm), wird das Bild
vor dem Senden um 90° nach links (gegen den Uhrzeigersinn) gedreht. Auf einem echten QL liest man das Etikett dann
quer zur Ausgabe; auf einem festen Etikett (z. B. 40 × 30 mm) erscheint es dadurch um 90° nach links gedreht.

Die Einstellung **Ausrichtung** in der Weboberfläche steuert die Korrektur:

| Wert | Verhalten |
| --- | --- |
| **Automatisch (BambuTagger/Bambuddy)** | Dreht die Seite um 90° im Uhrzeigersinn zurück, wenn die Rasterzeilenzahl ≥ druckbare Bandpunkte ist (BambuTagger-Regel). Für 50 mm Band mit 30 mm Etikettenlänge (354 < 554) bleibt sie unverändert. |
| **0° – unverändert** | QL-Raster wie ein echter QL-Drucker ausgeben (keine Drehung). |
| **90° rechts** | Immer 90° im Uhrzeigersinn drehen. Richtige Wahl, wenn ein BambuTagger-/Bambuddy-Etikett trotz Automatik 90° nach links gedreht herauskommt. |
| **90° links** | Immer 90° gegen den Uhrzeigersinn drehen (z. B. für bereits gedrehte Vorlagen). |

Nach einer Drehung werden Breite und Höhe des Motivs getauscht, bevor es in das Zielmedium eingepasst wird.
Ein 38-mm-Auftrag mit 400 Rasterzeilen (413 × 400 QL-Punkte = 35 × 33,9 mm) ist nahezu quadratisch. Auf einem
40 × 30 mm Etikett kann ein proportional eingepasstes Quadrat nicht gleichzeitig die volle Breite und Höhe nutzen.

### Einpassung und Sicherheitsrand

* **Proportional (Seitenverhältnis):** Standard. Skaliert nie hoch, verkleinert nur so weit wie nötig und zentriert.
  Das nahezu quadratische 38-mm-/400-Zeilen-Motiv ergibt mit 90°-Drehung ca. 29 × 30 mm – es bleibt also links und
  rechts viel Rand.
* **Etikett füllen (Breite + Höhe):** Skaliert X und Y unabhängig voneinander auf die nutzbare Fläche. Damit nutzt
  dasselbe Motiv z. B. 38 × 28 mm (bei 1 mm Sicherheitsrand ringsum) und füllt das 40 × 30 mm Etikett fast vollständig.
  Das Seitenverhältnis wird dabei bewusst gestreckt; für stark abweichende Formate ist ein passendes Template in
  BambuTagger/Bambuddy die bessere Lösung.
* **Sicherheitsrand (mm):** Bleibt an allen vier Seiten frei. Standard 1 mm; bei Etiketten, bei denen der untere Rand
  beschnitten wird oder die Etikettenlänge knapp bemessen ist, 1,5–2 mm verwenden. Der CT221B-Druckbereich ist
  standardmäßig auf 40 × 30 mm eingestellt; der Rand verhindert, dass Inhalt über die Etikettenkante hinausragt.

Die Einstellung `fitMode`/`marginMm` wird mit **Speichern & neu starten** übernommen; die Ausrichtung lässt sich
zusammen mit Einpassung und Rand auf der Seite **Bluetooth-Drucker** in der Karte **Zielmedium & Einpassung** ändern.

---

## Hardware und Voraussetzungen

* **M5Stack Atom Lite** (ESP32-PICO-D4, 4 MB Flash, kein PSRAM) – BLE und Bluetooth Classic; erforderlich für den Bixolon SPP-R200II
* **oder ESP32-S3 SuperMini** (ESP32-S3, 4 MB Flash, kein PSRAM, natives USB) – nur BLE; unterstützt den Clabel CT221B, nicht den Bixolon SPP-R200II (kein Bluetooth Classic auf dem ESP32-S3)
* **Zielgerät:**
  * **Clabel/ChiTeng CT221B** (203 dpi, max. 48 mm Druckbreite, Bluetooth LE / TSPL) – Atom Lite und ESP32-S3 SuperMini
  * **Bixolon SPP-R200II** (203 dpi, max. 48 mm Druckbreite, Bluetooth Classic SPP / ESC/POS, Label- oder 58-mm-Receipt-Papier) – nur M5Stack Atom Lite
* USB-C-Datenkabel für Atom Lite / ESP32-S3 SuperMini (Stromversorgung + Flashen)
* 2,4-GHz-WLAN (der ESP32 kann kein 5-GHz-WLAN)
* Passende Rolle, z. B. CT221B 50 × 30 mm Gap-Etiketten oder Bixolon 40 × 30 mm Etiketten / 58-mm-Endlospapier
* BambuTagger/Bambuddy mit Labelprinter-Unterstützung oder ein anderer QL-600-Rasterclient

### LED-Zustände

| LED | Bedeutung |
| --- | --- |
| Blau/Violett pulsierend | Einrichtungsmodus (Access Point, kein WLAN verbunden) |
| Gelb blinkend | Suche nach Drucker / Bluetooth-Verbindungsaufbau |
| Rot blinkend | Bluetooth-Fehler (Drucker nicht gefunden/verbunden) |
| Grün atmend | Verbunden, druckbereit |
| Orange blinkend | Drucker meldet kein Papier / Deckel offen / Fehler (CT221B) |
| Cyan blinkend | Druckauftrag wird verarbeitet |
| Magenta blinkend | Testdruck läuft |
| Weiß blinkend (Taste) | Werksreset-Countdown |

### Taste

* **Kurz drücken:** Bluetooth-Verbindung (BLE bei CT221B bzw. SPP bei Bixolon am Atom Lite) trennen und neu aufbauen.
* **5 Sekunden halten:** Konfiguration löschen (WLAN, Bluetooth-Adressen, Druckparameter) und neu starten → Einrichtungsmodus.
* **Pins:** Atom Lite RGB-LED GPIO 27, Taste GPIO 39. ESP32-S3 SuperMini onboard-WS2812-LED GPIO 48, BOOT-Taste GPIO 0. Bei Board-Varianten lassen sich die Pins mit den Build-Flags `-DLABELBUDDY_LED_PIN=...` und `-DLABELBUDDY_BUTTON_PIN=...` überschreiben.

---

## Flashen

### Mit PlatformIO (empfohlen)

Voraussetzungen: [PlatformIO](https://platformio.org/) (VS Code-Erweiterung oder CLI).

```bash
# M5Stack Atom Lite (ESP32-PICO-D4)
pio run -e atom -t upload
# ESP32-S3 SuperMini
pio run -e supermini -t upload
```

Alternativ mit explizitem Port:

```bash
pio run -e atom -t upload --upload-port COM5
pio run -e supermini -t upload --upload-port COM5
```

Der Atom Lite wird über seinen USB-Serial-Bridge erkannt, der ESP32-S3 SuperMini über seine native USB-CDC-Schnittstelle
(BOOT/GPIO0 beim Einstecken halten, falls der SuperMini nicht erscheint). Das Projekt ist auf `espressif32@6.8.0`
(Arduino-Core 2.0.x), `NimBLE-Arduino 1.4.3` und `ArduinoJson 6.21.5` festgelegt; die RGB-LED wird direkt über einen
dauerhaft konfigurierten RMT-Kanal angesteuert. Beide Builds nutzen die Partitionstabelle `partitions_labelbuddy.csv`
(zwei 2,03-MB-App-Slots à 2.031.616 Byte + 64 kB Reserve, NVS/OTA wie üblich) und passen in die 4 MB Flash.
Der Atom-Lite-Build enthält die vereinte NimBLE-/Bluedroid-Classic-Firmware (~2,03 MB); im ESP32-S3-SuperMini-Build
ist der Classic-SPP-Zweig nicht enthalten und die Firmware ist deutlich kleiner (~1,3 MB).

> **Einmaliger USB-/Factory-Flash ab v1.4.0 (Atom Lite):** Die ältere `min_spiffs.csv` hat nur 1.966.080-Byte-App-Slots; die
> vereinte Atom-Lite-Firmware (ca. 2,02 MB) ist größer. Deshalb muss v1.4.0 einmalig per USB (`pio run -e atom -t upload`)
> oder mit dem Factory-Image `BambuTagger-LabelBuddy.bin` ab Adresse `0x0` geflasht werden. Danach funktioniert
> GitHub-OTA wieder normal, weil die neue Partitionstabelle mitgeflasht ist.

Fertige Binaries liegen nach dem Build unter:

```text
.pio/build/atom/firmware.bin          (Atom Lite App, ab 0x10000)
.pio/build/atom/bootloader.bin        (Atom Lite Bootloader, ab 0x1000)
.pio/build/atom/partitions.bin        (Partitionstabelle, ab 0x8000)
.pio/build/supermini/firmware.bin     (ESP32-S3 SuperMini App, ab 0x10000)
.pio/build/supermini/bootloader.bin   (ESP32-S3 SuperMini Bootloader, ab 0x0)
.pio/build/supermini/partitions.bin   (Partitionstabelle, ab 0x8000)
```

### GitHub-Release (GitHub Action)

Die Action [`.github/workflows/release.yml`](.github/workflows/release.yml) baut und veröffentlicht die Firmware
automatisch zu jedem **veröffentlichten GitHub-Release**:

1. Auf GitHub ein Release mit einem semantischen Tag anlegen und veröffentlichen, z. B. **`v1.0.0`**
   (Schema `vX.Y.Z`; die Firmware übernimmt die Version ohne `v`, also `1.0.0`).
2. Die Action läuft automatisch und führt aus:
   * Host-Unit-Tests (`455 checks, 0 failures`)
   * Prüfung, ob Logo/Favicons in `src/web_assets.*` aktuell sind
   * Firmware-Builds für `m5stack-atom` (`env:atom`) und `esp32-s3-supermini` (`env:supermini`) inkl. Versionsstempel aus dem Tag (`scripts/version.py` → `src/build_version.h`)
   * Factory-Images, App-Images und OTA-Manifeste für beide Varianten (jeweils Version, Größe und SHA-256)
   * Anhängen der Dateien an das Release
3. Am Release hängen anschließend:

| Datei | Ziel | Inhalt | Flash-Adresse |
| --- | --- | --- | --- |
| `BambuTagger-LabelBuddy.bin` | M5Stack Atom Lite | Factory-Image: Bootloader + Partitionstabelle + `boot_app0` + App | `0x0` |
| `firmware.bin` | M5Stack Atom Lite | Nur App-Image (GitHub-OTA und manuelles Flashen) | `0x10000` |
| `firmware.json` | M5Stack Atom Lite | OTA-Manifest: Version, Dateigröße und SHA-256 von `firmware.bin` | – |
| `BambuTagger-LabelBuddy-S3.bin` | ESP32-S3 SuperMini | Factory-Image: Bootloader + Partitionstabelle + `boot_app0` + App | `0x0` |
| `firmware-s3.bin` | ESP32-S3 SuperMini | Nur App-Image (GitHub-OTA und manuelles Flashen) | `0x10000` |
| `firmware-s3.json` | ESP32-S3 SuperMini | OTA-Manifest: Version, Dateigröße und SHA-256 von `firmware-s3.bin` | – |
| `SHA256SUMS.txt` | beide | SHA-256-Prüfsummen aller Release-Dateien | – |

Factory-Image per esptool flashen (z. B. im Download-Ordner):

```bash
python -m esptool --chip esp32 write-flash 0x0 BambuTagger-LabelBuddy.bin
python -m esptool --chip esp32s3 write-flash 0x0 BambuTagger-LabelBuddy-S3.bin
```

Die Action kann auch manuell über **Actions → Release Firmware → Run workflow** gestartet werden. Dann wird kein
Release verändert; die Dateien stehen als Workflow-Artefakt `BambuTagger-LabelBuddy-firmware` zum Download bereit.
Lokal lässt sich die Version für einen Build über die Umgebungsvariable setzen:

```bash
LABELBUDDY_VERSION=v1.2.3 pio run -e atom
LABELBUDDY_VERSION=v1.2.3 pio run -e supermini
```

Ohne Tag/Umgebungsvariable meldet ein lokaler Build `0.0.0-dev`.

### GitHub-OTA (Firmware-Update aus der Weboberfläche)

Die Firmware kann sich direkt aus dem neuesten **veröffentlichten GitHub-Release** aktualisieren – ohne USB-Kabel und
ohne PlatformIO. Jeder Build nutzt sein eigenes Asset-Paar im Release, sodass Atom Lite und ESP32-S3 SuperMini
niemals gegenseitig die Firmware installieren:

| Build | Manifest | App-Image |
| --- | --- | --- |
| M5Stack Atom Lite (`env:atom`) | `firmware.json` | `firmware.bin` |
| ESP32-S3 SuperMini (`env:supermini`) | `firmware-s3.json` | `firmware-s3.bin` |

In der Weboberfläche gibt es dafür die Karte **Firmware-Update (GitHub)**:

1. **Nach Update suchen** lädt das Manifest des Builds über die stabile GitHub-Release-URL
   `https://github.com/VID-PRO/BambuTagger-LabelBuddy/releases/latest/download/firmware.json` (Atom Lite) bzw.
   `…/firmware-s3.json` (ESP32-S3 SuperMini) (kein API-Token, kein API-Ratelimit, kein großes Release-JSON auf dem
   Gerät) und vergleicht die Version mit der installierten Firmware (`LABELBUDDY_VERSION`).
2. **Auf vX.Y.Z aktualisieren** lädt das passende App-Image (`firmware.bin` bzw. `firmware-s3.bin`) über
   `…/releases/latest/download/<Datei>` (nur das App-Image) in den inaktiven OTA-Slot, berechnet während des
   Downloads die SHA-256-Prüfsumme und vergleicht sie mit dem Manifest.
3. Nur wenn Größe, Prüfsumme und das `file`-Feld des Manifests exakt passen, wird das Image mit `Update.end(true)` als
   bootfähig markiert und das Gerät startet neu. Bei jedem Fehler (Abbruch, Hash-Abweichung, Flash-Fehler) wird der
   OTA-Slot verworfen und die bisherige Firmware läuft weiter.

Voraussetzungen und Verhalten:

* Das Gerät muss im **WLAN (STA) mit Internetzugang** sein; im reinen Konfigurations-AP ist OTA nicht möglich.
* Das Release muss mit dem Release-Workflow gebaut worden sein und das passende Manifest samt App-Image enthalten
  (`firmware.json` + `firmware.bin` bzw. `firmware-s3.json` + `firmware-s3.bin`).
  Solange es kein veröffentlichtes Release (oder kein Manifest darin) gibt, meldet die Suche
  „Kein GitHub-Release oder keine firmware.json gefunden (HTTP 404)“ (der S3-Build sucht nach `firmware-s3.json`).
* Beide Varianten nutzen die Partitionstabelle `partitions_labelbuddy.csv` mit zwei 2.031.616-Byte-App-Slots. Der
  Atom-Lite-Build enthält die vereinte NimBLE-/Bluedroid-Classic-Firmware; beim S3-Build ist der Classic-Zweig nicht
  enthalten und die Firmware deutlich kleiner. Ein OTA-Update aus einer älteren Atom-Lite-Version mit `min_spiffs.csv`
  (1.966.080 Byte pro Slot) ist wegen der Größe nicht möglich → einmalig per USB/Factory-Image flashen.
* Während Suche/Download/Installation pausiert der Druckdienst und die aktive Bluetooth-Verbindung wird getrennt
  (schafft RAM für TLS). Im **CT221B-Modus** bleibt BLE bei einer Update-Suche aktiv und wird nur für den Download
  getrennt; im **Bixolon-Modus (nur Atom Lite)** wird Bluedroid Classic vor dem TLS-Zugriff beendet und der BT-Speicher
  freigegeben. Nach einer Update-Suche in diesem Modus startet das Gerät kurz neu (das Ergebnis bleibt im RTC-Speicher
  sichtbar), beim eigentlichen Update erfolgt der Neustart in die neue Firmware. Bluetooth wird danach automatisch
  wieder aufgebaut. Konfigurations-speichern, Testdruck und manueller Neustart sind währenddessen gesperrt.
* Der Fortschritt (Prozentbalken) und die Statusmeldung werden alle 2 s über `/api/status` aktualisiert; nach einem
  erfolgreichen Update lädt die Seite automatisch neu und zeigt die neue Version.
* API-Endpunkte: `POST /api/ota/check` und `POST /api/ota/update` (nur mit WLAN-Verbindung und ohne laufenden Druck).
* Integrität: Das Manifest kommt über HTTPS von GitHub; die ESP32-TLS-Verbindung prüft das Serverzertifikat derzeit
  nicht (`setInsecure()`), die eigentliche Absicherung gegen Übertragungsfehler ist die SHA-256-Prüfung gegen das
  Varianten-Manifest aus demselben Release. Es gibt keine kryptografische Signatur der Firmware – ein kompromittiertes
  GitHub-Konto könnte ein anderes Image veröffentlichen.

### Ersteinrichtung

1. Atom Lite oder ESP32-S3 SuperMini per USB mit Strom versorgen. Beim ersten Start gibt es keine WLAN-Daten → das Gerät öffnet den Access Point.
2. Mit Smartphone/PC verbinden:
   * **SSID:** `BambuTagger-LabelBuddy`
   * **Passwort:** `987654321` (wie beim BambuTagger-Gateway)
   * **Webseite:** `http://192.168.4.1/` (Captive Portal öffnet sich meist automatisch)
3. In der Weboberfläche WLAN auswählen (2,4 GHz!), Passwort eingeben, Einstellungen prüfen und **Speichern & neu starten**.
4. Nach dem Neustart verbindet sich das Gerät mit dem WLAN und meldet sich beim DHCP-Server mit dem Hostnamen
   `bambutagger-labelbuddy` an (im Router sichtbar). Die IP-Adresse steht danach in der Weboberfläche, im Router
   oder im seriellen Log (115200 Baud); mDNS läuft unter `bambutagger-labelbuddy.local`.
5. Schlägt die WLAN-Verbindung fehl, startet nach 15 Sekunden automatisch wieder der Access Point `BambuTagger-LabelBuddy`
   (der Verbindungsversuch läuft im Hintergrund weiter).

> Das Einrichtungs-WLAN ist WPA2-geschützt, die Weboberfläche selbst hat aber keine Anmeldung. Nur im eigenen LAN nutzen.

---

## BambuTagger / Bambuddy einrichten

**Einstellungen → Filament → Label printer** (Bezeichnung je nach Version):

| Feld | Wert |
| --- | --- |
| **Printer type** | Brother QL (network) |
| **Address** | `<IP-des-Geräts>:9100`, z. B. `192.168.1.50:9100` (oder `bambutagger-labelbuddy.local:9100`, wenn mDNS aufgelöst wird) |
| **Model** | **QL-600** |
| **Loaded tape** | Muss **exakt** dem virtuellen Band in der BambuTagger-LabelBuddy-Weboberfläche entsprechen |

Danach **Test print** in BambuTagger/Bambuddy auslösen oder direkt in der BambuTagger-LabelBuddy-Weboberfläche
**Testetikett senden** drücken.

### Virtuelles Band ↔ tatsächliches Etikett

Das **virtuelle Band** bestimmt, was BambuTagger/Bambuddy als eingelegtes QL-Band angezeigt bekommt und welche
Größe die Labels in der Software haben. Die **Zielmedien-Einstellungen** (Rollenbreite, Druckbreite, Etikettenhöhe)
bestimmen, was der angeschlossene Drucker (CT221B oder Bixolon SPP-R200II) tatsächlich bedruckt. Beide sind unabhängig:

| Virtuelles QL-Band | BambuTagger/Bambuddy „Loaded tape“ | Typisches Zielmedium | Ergebnis |
| --- | --- | --- | --- |
| 50 mm Endlosband | 50 mm continuous (DK-22223) | 50 × 30 mm | Empfohlen. Bei Etikettenlänge 30 mm in BambuTagger fast genau 48 × 30 mm |
| 62 × 29 mm | 62 × 29 mm die-cut (DK-11209) | 50 × 30 mm | 58,9 × 22,9 mm Motiv wird auf 48 × 18,7 mm verkleinert und zentriert |
| 62 mm Endlosband | 62 mm continuous | 50 × 30 mm | Motiv wird auf 48 mm Breite verkleinert |
| 29 × 90 mm | 29 × 90 mm die-cut (DK-11201) | 50 × 30 mm | 25,9 × 83,9 mm → 8,7 × 28 mm, sehr klein; nur sinnvoll mit passendem Ziel |
| 38 / 29 / 12 mm | Passendes continuous-Band | 50 × 30 mm | Bleibt physikalisch klein und wird mittig gedruckt (kein Hochskalieren) |

**Wichtig:** Wenn BambuTagger/Bambuddy „The printer has … tape loaded, the settings say …“ meldet, ist das
virtuelle Band in der Weboberfläche anders eingestellt als „Loaded tape“ in der Software. Einfach angleichen.

**Empfehlung für den Start:** Virtuelles Band **50 mm Endlosband**, CT221B **50 / 48 / 30 mm**, Lücke **2 mm**,
Medien-Setup an. In BambuTagger/Bambuddy eine Rolle mit 30 mm Länge (z. B. 50 × 30 mm) verwenden.

### Bixolon SPP-R200II einrichten

1. Auf der Seite **Bluetooth-Drucker** als Zielgerät **Bixolon SPP-R200II – Bluetooth Classic SPP / ESC/POS** wählen. Dieses Zielgerät ist nur beim M5Stack Atom Lite verfügbar; der ESP32-S3 SuperMini hat kein Bluetooth Classic und bietet es nicht an.
2. Bluetooth-Adresse eintragen. Sie steht im Selbsttest des Druckers (Bluetooth BD address) oder lässt sich über
   **Bluetooth-Geräte suchen** in der Weboberfläche ermitteln; ein Klick auf einen Treffer übernimmt die Adresse.
   Pairing-PIN ist standardmäßig `0000` (anpassbar), SPP-Kanal `0` ermittelt den Kanal automatisch per SDP.
3. Papierart wählen:
   * **Gap-Etiketten** oder **Schwarzmarken** → Label-Modus. Rollenbreite z. B. `58 mm`, Druckbreite z. B. `48 mm`
     (max. 48 mm), Etikettenhöhe z. B. `30 mm`. Nach dem Speichern/Neustart und Verbinden einmal **Label kalibrieren**
     drücken – der SPP-R200II zieht dabei 3 Etiketten ein und speichert die Gap-Erkennung. Alternativ den Drucker vorab
     per Taste/Utility in den Label-Modus versetzen und kalibrieren.
   * **Endlos / Quittung** → Receipt-Modus für 57-/58-mm-Endlospapier (z. B. Rollenbreite `57 mm`, Druckbreite `48 mm`, Etikettenhöhe `30 mm`). Die Etikettenhöhe bestimmt die Bildhöhe; nach dem
     Druck wird um die eingestellten **Millimeter** (Standard 3 mm, `ESC J 24`) vorgeschoben.
4. **Speichern & neu starten**. Der Atom Lite initialisiert nun Bluetooth Classic (SPP-Master) statt BLE und verbindet
   sich automatisch mit dem Bixolon. Der Testdruck sendet ein 40 × 30 mm Rasterbild im ESC/POS-Format; das Bitmap wird
   in der 48-mm-Druckbreite (384 Punkte) zentriert.

---

## Weboberfläche

Die Seite ist unter `http://<IP-des-Geräts>/` erreichbar, funktioniert ohne externe Ressourcen und folgt dem
Look &amp; Feel des **BambuTagger-Gateway**: dunkle Flächen, Mint-Akzent, Sidebar mit Logo und Navigation, große
Hero-Überschriften, Karten mit Eyebrow/Title und eine Live-Status-Leiste rechts (auf schmalen Bildschirmen ausblendet).
Logo und Favicon sind direkt in die Firmware eingebettet (`Logo/bambutagger.png` für die Sidebar,
`Logo/favicon.svg`, `Logo/favicon.ico`, `Logo/klein.png`).

| Seite | Inhalt |
| --- | --- |
| **Übersicht** | Hero mit Bridge-Status, Kennzahlen (Aufträge, Etiketten, Fehler, Laufzeit), QL-600-Adresse mit Kopierbutton, letzter Druck/Umwandlung, Testetikett-Button, Live-Protokoll |
| **QL-600** | Virtuelles QL-600-Band (Medium, das an BambuTagger/Bambuddy gemeldet wird), Druckeradresse, Auftrags-/Etikettenzähler |
| **Bluetooth-Drucker** | Zielgerät (CT221B / Bixolon SPP-R200II), Zielmedium (Breite/Höhe/Lücke/Dichte/Tempo), Ausrichtung, Einpassung, Sicherheitsrand, Medien-Setup, Bluetooth-Verbindung; bei CT221B BLE-Filter/Adresse, bei Bixolon Bluetooth-Classic-Adresse, PIN, SPP-Kanal, Vorschub, Gerätesuche und Label-Kalibrierung |
| **Netzwerk** | Aktueller WLAN-/Hotspot-Status, WLAN-Scan, SSID/Passwort, Hostname, offenes WLAN |
| **Firmware** | Gerät &amp; Version, RAM-/Flash-Auslastung, GitHub-OTA mit Fortschrittsbalken und Status, Neustart |
| **Anleitung** | BambuTagger/Bambuddy-Einrichtung, Bandtabelle, Tipps zu Ausrichtung/Einpassung, LED- und Tastenerklärung |

Änderungen an WLAN, Band, Etikett, Ausrichtung/Einpassung und Bluetooth werden mit **Speichern &amp; neu starten**
übernommen (auf den Seiten Netzwerk und Drucker).

* **Drucker & Verbindung:** Zielgerät-Auswahl; bei CT221B BLE-Status, Gerätename, Adresse, RSSI, MTU, Akkustand
  (falls gemeldet), Etikettenstatus, Buttons **Verbindung neu aufbauen** / **BLE-Adresse vergessen**; bei Bixolon
  SPP-Status, Adresse, Modus, **Bluetooth-Geräte suchen**, **Verbindung neu aufbauen**, **Label kalibrieren**.
* **QL-600-Emulation:** aktuelles virtuelles Band, fertige Druckeradresse zum Kopieren, aktive TCP-Verbindung,
  Zähler (Aufträge, Etiketten, Fehler), letzte Umwandlung, letzte Meldung.
* **Testdruck & Protokoll:** **Testetikett senden** druckt direkt ein Testmuster im Format des gewählten Zielgeräts
  (CT221B: TSPL; Bixolon: ESC/POS-Raster, Rahmen/Text/Balken/Diagonalen). Damit lässt sich die Bluetooth-Strecke
  unabhängig von BambuTagger prüfen. Das Protokoll zeigt Statusabfragen, Drucke, Umwandlungswerte und Fehler.
* **Einrichtung:** WLAN, Zielgerät, virtuelles Band, Zielmedium, Bluetooth-Parameter. Änderungen werden erst mit
  **Speichern & neu starten** aktiv.

### Konfigurationsfelder

| Feld | Standard | Bedeutung |
| --- | --- | --- |
| WLAN-Name / Passwort | – | 2,4-GHz-Netz. Passwort leer lassen = gespeichertes Passwort behalten; „Offenes WLAN“ löscht es |
| Hostname | `bambutagger-labelbuddy` | mDNS-Name (Kleinbuchstaben, Ziffern, Bindestrich) |
| Virtuelles Band | `50` | QL-Medium, das der Proxy meldet (12, 29, 38, 50, 54, 62, 29x90, 62x29) |
| Rollenbreite | `50 mm` | Physische Breite der CT221B-Rolle; TSPL-`SIZE`-Breite |
| Druckbreite | `48 mm` | Bedruckbare Breite; entspricht Bytes pro Bitmap-Zeile (1 Byte = 8 Punkte). Max. 48 |
| Etikettenhöhe | `30 mm` | Etikettenlänge; Bitmap-Höhe = Höhe × 8 Zeilen |
| Lücke | `2 mm` | Abstand bei Gap-/Schwarzmarkenetiketten |
| Medienart | Gap | Gap-Etiketten, Schwarzmarken oder Endlos |
| Dichte | `8` | TSPL-`DENSITY` 0–15. Bei zu dunklem Druck oder Hitzestau niedriger (z. B. 0–4) |
| Tempo | `3` | TSPL-`SPEED` 1–12 |
| Ausrichtung | Automatisch | `Automatisch` (BambuTagger-Regel), `0°` (QL-Raster unverändert), `90° rechts`, `90° links` |
| Einpassung | Proportional | `Proportional` (Seitenverhältnis, kein Hochskalieren) oder `Etikett füllen` (Breite + Höhe) |
| Sicherheitsrand | `1 mm` | Freiraum an allen Seiten (0–5 mm), verhindert Überlauf über die Etikettenkante |
| Medien-Setup mitsenden | an | Sendet `SIZE`, `GAP`/`BLINE`, `DIRECTION`, `REFERENCE`, `OFFSET` (wie die Clabel-App). Bei Vorschub-/Stauproblemen ausschalten |
| Geräte-Namensfilter | `CT221B` | Teilstring, der im BLE-Gerätenamen vorkommen muss (nur CT221B) |
| BLE-Adresse | automatisch | Wird nach dem ersten Verbinden gespeichert. Leer = bei jedem Start neu scannen (nur CT221B) |
| Zielgerät | CT221B | `Clabel CT221B` (BLE/TSPL) oder `Bixolon SPP-R200II` (Bluetooth Classic SPP/ESC/POS) |
| Bixolon-Adresse | – | Bluetooth-Classic-Adresse `aa:bb:cc:dd:ee:ff` des SPP-R200II |
| Pairing-PIN | `0000` | PIN für die Classic-Bluetooth-Kopplung |
| SPP-Kanal | `0` | `0` = automatisch per SDP ermitteln, sonst fester Kanal 1–30 |
| Vorschub nach Druck | `3 mm` | Receipt-Modus: Papiervorschub nach jedem Rasterbild in mm (0–31, umgesetzt als `ESC J n` mit 0,125-mm-Schritten) |

---

## Technische Details

### Brother-QL-600-Seite (TCP 9100)

Der Proxy verhält sich wie ein QL-600 mit dem gewählten Medium:

* **Statusantwort (32 Byte):** `80 20 42 34 47 30 00 00 [err1] [err2] <Breite> <Medientyp 0A/0B> 00 00 03 00 00 <Länge> <Statustyp> 00 ...`
  * `47` = Modellcode `G` (QL-600)
  * Medientyp `0A` = Endlosband, `0B` = gestanzt
  * Statustyp `00` = Antwort auf Anfrage, `01` = Druck abgeschlossen, `02` = Fehler
  * Fehlerbits: u. a. `err1 Bit 0` = kein Medium, `err1 Bit 5` = Drucker aus, `err2 Bit 2` = Kommunikationsfehler,
    `err2 Bit 4` = Deckel offen
* **Status vor dem Druck:** Ist das Zielgerät (CT221B per BLE bzw. Bixolon per SPP) nicht verbunden, meldet der Proxy
  „Printer turned off“ + „Communication error“. BambuTagger/Bambuddy bricht dann vor dem Senden ab, statt einen
  Auftrag ins Leere zu schicken.
* **Nach jeder Seite:** Status `Druck abgeschlossen`; BambuTagger/Bambuddy zählt die bestätigten Etiketten.
* **Mehrseitige Aufträge:** Jede Seite wird einzeln umgewandelt, gedruckt und bestätigt.

Unterstützte Befehle: `ESC @`, `ESC i S`, `ESC i a`, `ESC i z`, `ESC i M`, `ESC i A`, `ESC i K`, `ESC i d`,
`ESC i !`, `ESC i B`, `M`, `g`, `Z`, `FF (0C)`, `SUB (1A)`; `00`-Invalidate-Bytes und unbekannte Befehle werden ignoriert.
Hochauflösender 600-dpi-Vorschub (`ESC i K` Bit 6) wird bei der Skalierung berücksichtigt. Farbe (2-Color)
und Schneidemechanik werden nicht unterstützt (weder CT221B noch SPP-R200II haben einen Cutter).

### CT221B-Seite (BLE → TSPL)

Der CT221B spricht TSPL (203 dpi). Gesendet wird pro Etikett:

```text
SIZE 50 mm,30 mm                 (nur mit Medien-Setup)
GAP 2 mm,0 mm                    (oder BLINE ... / GAP 0 mm,0 mm)
DIRECTION 0,0
REFERENCE 0,0
DENSITY 8
OFFSET 0 mm
SPEED 3
CLS
BITMAP 0,0,48,240,1,<48 × 240 Byte Binärdaten>
PRINT 1,1
```

* **BITMAP-Breite in Bytes:** Die CT221B-Firmware erwartet an dieser Stelle Bytes, nicht Punkte – ein Byte
  entspricht 8 Punkten = 1 mm. 48 Bytes = 384 Punkte = 48 mm. Das entspricht dem Vendor-Treiber und der
  Android/iOS-Referenz.
* **Bitwertung:** `0` = schwarz, `1` = weiß. Die Bitmap ist mit `0xFF` vorbelegt und wird nur an schwarzen Stellen gelöscht.
* **Ohne Medien-Setup:** Nur `DENSITY`, `SPEED`, `CLS`, `BITMAP`, `PRINT` (wie der Linux-CUPS-Treiber). Der CT221B
  nutzt dann seine zuletzt kalibrierte Etikettenlänge. Neu kalibrieren: Drucker einschalten und Power-Taste doppelt drücken.
* **BLE-Service:** `49535343-fe7d-4ae5-8fa9-9fafd205e455`; Write `…-8841-43f4-a8d4-ecbe34729bb3` (Fallback `…-aca3-481c-91ec-d85e28a60318`),
  Notify `…-1e4d-4bd9-ba61-23c647249616`. Nach dem Verbinden wird der Clabel-Handshake `DD 00 05 04 00 00 E5 DD`
  und eine Statusabfrage `DD 00 05 03 00 00 E5 DD` gesendet. Status-/Akku-Frames werden passiv ausgewertet.
* **MTU:** Das Gerät wünscht sich 247 Byte; nutzbar sind `MTU − 3` (max. 244) pro Write ohne Response.
  Bei kleiner MTU wird automatisch in kleinere Stücke zerlegt; der Druck dauert dann länger.

### Bixolon SPP-R200II (Bluetooth Classic SPP → ESC/POS)

Der SPP-R200II wird als **SPP-Master** über Bluedroid Classic angesteuert. Da ESP32 NimBLE und Bluedroid Classic
nicht gleichzeitig betreiben kann, wird pro Start genau ein Funkstack initialisiert (`printerType`):
CT221B → NimBLE im BLE-Modus; Bixolon → Bluedroid Classic im **Classic-only-Modus** (der BLE-Controller-Speicher wird
vorher freigegeben). Der SPP-R200II druckt mit 203 dpi und max. 48 mm Breite (384 Punkte).

Pro Etikett wird ein ESC/POS-Rasterbild gesendet:

```text
GS v 0 0 48 0 <rowsL> <rowsH>      (1D 76 30 00 30 00 ...)
<48 Byte pro Zeile, 1 = schwarz, 0 = weiß>
Initialisieren: ESC @ (1B 40) vor jedem Druck – leert den Druckpuffer und setzt den
                Standardmodus (Receipt). BS L R wird bewusst NICHT gesendet, weil es im
                Receipt-Modus ungültig ist und sonst Zeichen im Puffer landen (GS v 0 würde
                die Rasterdaten dann als Text drucken).
Label-Modus:    ESC @ + BS L L (1B 40 08 4C 4C), nach dem Bild CR (0D)
Receipt-Modus:  nur ESC @, nach dem Bild ESC J n (1B 4A n, 0,125-mm-Punkte)
Kalibrieren:    ESC @ + BS L L + BS L A (1B 40 08 4C 4C 08 4C 41) – zieht 3 Etiketten ein
```

* **Bitwertung:** Die QL-Konverter-Bitmap nutzt `0` = schwarz, `1` = weiß; für ESC/POS wird jedes Bit invertiert
  (`1` = schwarz). Die Zeilen werden auf 384 Punkte (48 Byte) zentriert, auch wenn die konfigurierte Druckbreite
  schmaler ist (z. B. 40 mm = 320 Punkte → 32 Punkte weißer Rand links/rechts).
* **Große Höhen:** `GS v 0` erlaubt max. 1662 Zeilen pro Block; die Firmware teilt größere Bilder automatisch in
  Blöcke à 1600 Zeilen und streamt die Daten ohne vollständige Kopie im RAM.
* **Streaming (0°/Auto ohne 90°-Drehung):** Der QL-Konverter sendet jede fertige Ausgabezeile direkt in den
  ESC/POS-Rasterstrom, statt die 9,6 kB große Ziel-Bitmap (40 × 240 Byte) zu puffern. Das hält den Heap auch bei
  direkt aufeinanderfolgenden Aufträgen frei. Bei 90°-Drehung wird weiterhin ein Bitmap benötigt (mehr RAM).
* **Label-Modus (Gap/Schwarzmarken):** Vor jedem Druck wird `ESC @` + `BS L L` gesendet (setzt den Puffer zurück und schaltet in den Label-Modus); nach jedem Bild `CR`, das laut
  Bixolon-Befehlssatz bis zur nächsten Druckposition (nächstes Etikett) vorschiebt. Nach dem ersten Umschalten in den
  Label-Modus einmal kalibrieren (`BS L A`), damit der Reflexionssensor die Etikettenlücke sicher erkennt; die
  Weboberfläche bietet dafür **Label kalibrieren** (nur bei Gap/Schwarzmarken).
* **Receipt-Modus (Endlos / Quittung):** Vor jedem Druck genügt `ESC @` (Standardmodus ist Receipt; `BS L R` ist dort ungültig und würde den Puffer verschmutzen); nach jedem Bild `ESC J n` (Drucken und um n Punkte
  vorschieben, 0,125 mm pro Punkt) mit dem konfigurierten Vorschub in mm (Standard 3 mm = 24 Punkte). Die
  Etikettenhöhe bestimmt die Höhe des Rasterbilds.
* **Kopplung:** Pairing-PIN wird über `BluetoothSerial::setPin()` gesetzt (Standard `0000`), SPP-Kanal `0` ermittelt
  den Kanal per SDP; alternativ fester Kanal 1–30. Die Adresse wird in der Konfiguration gespeichert.
* **Speicher:** Bluedroid Classic + WLAN lassen auf dem Atom Lite nur ca. 27 kB freien Heap (nach Verbindung).
  Deshalb sind die JSON-Dokumente der Weboberfläche klein (4 kB), das Log-Band klein gehalten, mDNS im Bixolon-Modus
  deaktiviert, die RGB-LED über einen dauerhaft eingerichteten RMT-Kanal angesteuert und vor jedem OTA-Vorgang wird
  Bluetooth samt Controller-Speicher freigegeben. Der QL-Konverter berechnet die horizontalen Spans ohne zusätzliche
  Puffer und gibt seine Seitenpuffer nach jedem Druck wieder frei.

### Datenfluss und Threads

* **loop-Task (Core 1):** Weboberfläche, WLAN/mDNS/DNS, LED, Taste.
* **PrintServer-Task (Core 0):** TCP-Annahme, QL-Parser, Konverter, Bluetooth-Verbindung (NimBLE oder SPP),
  Schreibvorgänge, Bixolon-Gerätesuche/-Kalibrierung.
* **Bluetooth-Host-/Controller-Tasks:** NimBLE (CT221B) oder Bluedroid Classic (Bixolon); Events/Callbacks
  aktualisieren den gemeinsamen Status unter einem Mutex.
* **OTA-Task:** Wird erst nach Pausieren des Druck-Tasks und (im Bixolon-Modus) Freigabe des BT-Speichers erstellt;
  danach stehen für TLS/Download ausreichend Heap bereit.
* Ein Druckauftrag blockiert absichtlich den PrintServer-Task (wie ein echter Drucker mit einem Job gleichzeitig).
  Weboberfläche und Statusabfragen bleiben erreichbar.

---

## Protokolltest ohne BambuTagger

Mit der Weboberfläche:

1. **Testetikett senden** drücken → das gewählte Zielgerät (CT221B oder Bixolon SPP-R200II) muss ein aufrechtes,
   nicht gespiegeltes Testmuster drucken.
2. In BambuTagger/Bambuddy **Test print** auslösen → Status muss „Test label sent. Printer answered: 50 mm continuous tape“ (o. ä.) melden.

Ein Python-Simulator, der einen echten QL-600-Auftrag (wie Bambuddy ihn erzeugt) an den Proxy schickt, ist in
[`tools/send_test_job.py`](tools/send_test_job.py) enthalten (benötigt Python 3; optional Pillow für eigene Bilder).

---

## Selbst testen / entwickeln

### Host-Tests des Protokollkerns

Der Kern (`src/ql_protocol.cpp`, `src/bixolon_protocol.cpp`) hängt nicht von Arduino ab. Die Tests prüfen Statusbytes,
PackBits, Parser-Fragmentierung, zwei Seiten, 600-dpi-Vorschub, unvollständige Seiten, Zentrierung/Skalierung
für alle Bandtypen, die TSPL-Header sowie die ESC/POS-Rasterheader, Bit-Invertierung, Zentrierung auf 384 Punkte,
Label-/Receipt-Footer und Bixolon-Modus-/Kalibrierbefehle.

```bash
# Linux/macOS
g++ -std=c++17 -Wall -Wextra -Werror -Isrc test/test_core.cpp src/ql_protocol.cpp src/bixolon_protocol.cpp -o test_core && ./test_core

# Windows mit Visual Studio Build Tools
cl /nologo /std:c++17 /EHsc /W3 /I src test\test_core.cpp src\ql_protocol.cpp src\bixolon_protocol.cpp /Fe:test_core.exe && test_core.exe
```

Erwartete Ausgabe: `455 checks, 0 failures` (Stand dieses Projekts).

### Firmware bauen

```bash
pio run -e atom
```

---

## Projektstruktur

```text
platformio.ini              PlatformIO-Umgebungen: env:atom (Atom Lite) und env:supermini (ESP32-S3 SuperMini)
partitions_labelbuddy.csv   Partitionstabelle: zwei 2,03-MB-OTA-Slots (beide Board-Varianten)
src/
  board.h                   Board-Auswahl: Classic-BT-Flag, LED-/Tasten-Pins, OTA-Assetnamen
  main.cpp                  Setup, Loop, RGB-LED, Taste, Werksreset
  config.h/.cpp             Konfiguration (NVS/Preferences), Validierung
  network.h/.cpp            WLAN-STA, Fallback-AP, Captive-Portal-DNS, mDNS
  web_ui.h/.cpp             HTTP-API und Webserver
  web_page.h                eingebettete Weboberfläche (HTML/CSS/JS, deutsch; Karten-Layout)
  web_assets.h/.cpp         eingebettetes BambuTagger-Logo und Favicons (PROGMEM, generiert)
  ble_printer.h/.cpp        NimBLE-Central für CT221B, Scan/Connect, BLE-Writes, Benachrichtigungen
  bixolon_printer.h/.cpp    Bluedroid-Classic-SPP-Master; auf dem ESP32-S3 zu sicheren No-op-Stubs kompiliert
  bixolon_protocol.h/.cpp   ESC/POS-Rasterheader/-zeilen/-footer und Bixolon-Befehle (Arduino-frei)
  print_server.h/.cpp       TCP-Port 9100, QL-Handler, Zielgerät-Dispatch, Status, Testdruck
  ota.h/.cpp                GitHub-Release-OTA: Manifest, SHA-256, Update.h, Fortschritt, Bixolon-Check
  ql_protocol.h/.cpp        QL-Rasterparser, Bandtabelle, Konverter, TSPL-Builder (Arduino-frei)
  test_pattern.h/.cpp       Testetikett (Bitmap)
  app_state.h/.cpp          gemeinsamer Status (inkl. OTA), RTC-Persistenz, Log-Ringpuffer
  version.h                 Versions-Fallback (build_version.h wird generiert)
  led-RMT-Treiber           in main.cpp (WS2812/SK6812 direkt über RMT, ohne Adafruit NeoPixel)
scripts/version.py          PlatformIO-Extra-Script: Version aus Release-Tag/Git-Tag
scripts/make_manifest.py    erzeugt dist/firmware.json (Atom) bzw. dist/firmware-s3.json (S3) für OTA
.github/workflows/release.yml  GitHub Action: Tests, Builds beider Boards, Factory-Images, OTA-Manifeste, Release-Anhang
test/test_core.cpp          Host-Unit-Tests (inkl. Ausrichtung/Skalierung)
tools/send_test_job.py      QL-600-Testauftrag per TCP senden
tools/embed_assets.py       Logo/Favicons aus Logo/ in src/web_assets.* einbetten
docs/PROTOCOL.md            ausführlichere Protokollnotizen
```

Logo oder Favicon geändert? Dateien in `Logo/` austauschen und `python tools/embed_assets.py` ausführen; danach neu bauen.

---

## Fehlerbehebung

| Symptom | Ursache / Lösung |
| --- | --- |
| Webseite nicht erreichbar | Nach dem Flashen `BambuTagger-LabelBuddy` / `bambutagger-labelbuddy` verbinden und `http://192.168.4.1/` öffnen. Nach WLAN-Verbindung die IP im Router suchen; `bambutagger-labelbuddy.local` versuchen. 5-GHz-WLAN wird nicht unterstützt. |
| BambuTagger meldet „Label printer not reachable“ | Falsche IP/Port, anderes WLAN, Port 9100 blockiert. IP in der Weboberfläche mit der Adresse in BambuTagger vergleichen. |
| „Printer reports: printer turned off, communication error“ | Das Gerät hat keine BLE-Verbindung zum CT221B. CT221B einschalten, in Reichweite bringen, Weboberfläche → **Verbindung neu aufbauen** oder **BLE-Adresse vergessen**. Protokoll prüfen: „CT221B nicht gefunden“ → Namensfilter anpassen. |
| „The printer has … tape loaded, the settings say …“ | Virtuelles Band auf der Seite QL-600 ≠ „Loaded tape“ in BambuTagger/Bambuddy. Beide auf denselben Wert stellen. |
| „The label printer did not confirm all labels“ | BLE-Übertragung wurde unterbrochen oder war zu langsam. Abstand verringern, Störquellen (USB-3.0, viele WLAN-Clients) reduzieren, Protokoll ansehen. Bei sehr kleinen MTU dauert ein Etikett länger. |
| Etikett wird schief/versetzt/zu lang gedruckt | `SIZE`/`GAP` passt nicht zur eingelegten Rolle → **Medien-Setup mitsenden** ausschalten, CT221B mit Doppelklick auf Power neu kalibrieren. Rollenbreite/Druckbreite/Höhe/Lücke prüfen. |
| Vorschub stoppt mitten im Etikett / Stau | Dichte zu hoch (Hitzeschutz) → Dichte auf 0–4 senken. `SIZE/GAP`-Setup deaktivieren. |
| Druck ist blass | Dichte erhöhen (z. B. 10–12), aber nicht über 15; frisches Thermopapier verwenden. |
| Etikett ist 90° nach links gedreht | BambuTagger/Bambuddy hat das Querformat-Etikett vor dem Senden um 90° nach links gedreht. In der Weboberfläche unter **Bluetooth-Drucker → Ausrichtung** `90° rechts (im Uhrzeigersinn)` wählen (oder `Automatisch`, wenn die Rasterzeilenzahl ≥ druckbare Bandpunkte ist). Danach neu drucken. |
| Motiv nutzt nicht die Etikettenbreite / ragt unten heraus | Das QL-Motiv ist oft nahezu quadratisch (z. B. 35 × 33,9 mm bei 38-mm-Band und 400 Zeilen) und wird proportional auf 29 × 30 mm eingepasst. **Einpassung → Etikett füllen** und **Sicherheitsrand 1–2 mm** wählen, damit es die nutzbare Breite/Höhe ausfüllt und innerhalb des Etiketts bleibt. Alternativ in BambuTagger/Bambuddy ein Template/Länge im passenden Seitenverhältnis (z. B. 40 × 30 mm) verwenden. |
| Druck ist gespiegelt oder auf dem Kopf | Sollte nicht vorkommen; Testetikett prüfen. Wenn das Testetikett korrekt ist, liegt es an der QL-Ausrichtung der Software. Bitte Protokoll/Issue mit Angabe von Band und Zielgröße melden. |
| `CT221B nicht gefunden` | CT221B muss eingeschaltet und **nicht** mit einem anderen Gerät (z. B. Handy-App) verbunden sein. Nur ein BLE-Central gleichzeitig. Filter auf `CT221B` stellen, Adresse vergessen und neu suchen. |
| Bixolon SPP-R200II verbindet nicht | Zielgerät auf Bixolon stellen, Adresse prüfen (Selbsttest: Bluetooth BD address oder **Bluetooth-Geräte suchen**), PIN (Standard `0000`) und Kanal (meist `0` = automatisch) kontrollieren. Drucker eingeschaltet, gekoppelt/nicht mit anderem Gerät verbunden und in Reichweite? Ggf. **Verbindung neu aufbauen**. |
| Bixolon druckt leere/verschobene Etiketten oder Vorschub falsch | Im Label-Modus einmal **Label kalibrieren** ausführen (3 Etiketten werden eingezogen) und Gap-Etiketten verwenden; im Receipt-Modus **Endlos / Quittung** wählen und Vorschub in mm anpassen. Rollenbreite/Druckbreite/Höhe prüfen (max. 48 mm Druckbreite, 203 dpi). |
| Bixolon-Modus: Weboberfläche reagiert träge | Bluedroid Classic belegt viel RAM; während Verbindungsaufbau/Gerätesuche oder OTA kann die Seite kurz nicht erreichbar sein. Nach wenigen Sekunden neu laden. |
| Erstes Drucken nach dem Start schlägt fehl | Der erste BLE-Scan dauert ca. 4–5 s. Nach dem Booten kurz warten, bis die LED grün ist bzw. die Weboberfläche „Verbunden“ zeigt. |
| Testetikett wird gedruckt, aber BambuTagger nicht | Dann funktioniert die BLE-Strecke; Problem liegt bei TCP/Band-Einstellungen. Virtuelles Band und BambuTagger-Medium abgleichen, IP/Port prüfen. |
| Bixolon-Ziel fehlt beim ESP32-S3 SuperMini | Erwartet: Der ESP32-S3 hat kein Bluetooth Classic. Mit dem ESP32-S3 SuperMini den Clabel CT221B nutzen oder für den Bixolon SPP-R200II einen M5Stack Atom Lite verwenden. |
| ESP32-S3 SuperMini wird zum USB-Flashen nicht erkannt | BOOT-Taste (GPIO0) beim Einstecken gedrückt halten, um in den Download-Modus zu gelangen, und ein datenfähiges USB-C-Kabel verwenden. Das Board erscheint als nativer USB-CDC-Port. |
| Kein Zugriff auf `bambutagger-labelbuddy.local` | mDNS wird nicht von allen Systemen aufgelöst. IP-Adresse verwenden. |
| OTA: „Kein GitHub-Release oder keine firmware.json / firmware-s3.json gefunden (HTTP 404)“ | Es gibt noch kein veröffentlichtes Release oder dem Release fehlt das passende Manifest-/App-Paar (`firmware.json`/`firmware.bin` für Atom Lite, `firmware-s3.json`/`firmware-s3.bin` für ESP32-S3 SuperMini). Ein Release mit Tag `vX.Y.Z` anlegen und veröffentlichen; die Release-Action muss die Dateien anhängen. |
| OTA: „firmware.json nicht lesbar“ / „firmware-s3.json nicht lesbar“ oder „Download fehlgeschlagen (HTTP 5xx)“ | Manifest/Asset unvollständig oder GitHub gerade nicht erreichbar. Release prüfen und Update erneut starten; die alte Firmware bleibt in jedem Fehlerfall aktiv. |
| OTA: Hash-Fehler | Zwischen Manifest- und Firmware-Download wurde ein neues Release veröffentlicht oder der Download war unvollständig. Erneut suchen und installieren. |
| OTA-Button ausgegraut / „Waehrend eines Druckauftrags…“ | Gerade läuft ein Druck- oder Testauftrag bzw. ein anderes OTA. Warten, bis die Karte „Druckbereit“ zeigt, und erneut versuchen. |

---

## Grenzen

* Max. **48 mm** Druckbreite (384 Punkte) und 203 dpi bei CT221B und Bixolon SPP-R200II; 62-mm-QL-Designs werden verkleinert.
* Kein Schneiden (weder CT221B noch SPP-R200II haben einen Cutter); QL-Schneidbefehle werden ignoriert.
* Kein 2-Farb-Druck, kein ESC/P-Textmodus, kein P-touch-Template-Modus.
* CT221B (BLE/NimBLE) und Bixolon (Bluetooth Classic/Bluedroid) sind pro Start exklusiv; Umschalten erfordert einen Neustart. Der **ESP32-S3 SuperMini** hat kein Bluetooth Classic und unterstützt daher **nur den CT221B**; der Bixolon SPP-R200II benötigt einen M5Stack Atom Lite.
* Nur ein TCP-Client gleichzeitig (wie beim echten QL-600); weitere Verbindungen warten in der Warteschlange.
* Der erste BLE-Verbindungsaufbau kann einige Sekunden dauern; bei sehr langer Etikettenhöhe (bis 250 mm) entsprechend
  länger für die BLE-Übertragung.
* Keine Authentifizierung auf Port 9100 oder der Weboberfläche.
* GitHub-OTA prüft die SHA-256-Prüfsumme gegen das Varianten-Manifest (`firmware.json` / `firmware-s3.json`) aus dem Release, aber nicht die TLS-Zertifikatskette
  des GitHub-Servers und besitzt keine eigene kryptografische Signatur (siehe Abschnitt GitHub-OTA).
* Der komplette Pfad (TCP-Status, QL-Rasterparser, Konverter, BLE-Übertragung, Testetikett) wurde auf einem
  M5Stack Atom Lite mit einem CT221B-R2RF verifiziert. Die Einbindung in eine konkrete BambuTagger-/Bambuddy-Instanz
  und andere CT221B-Firmwarestände können abweichen. Falls dein CT221B im BLE-Modus andere Dienst-UUIDs oder ein
  anderes Timing benötigt, sind die Konstanten in `src/ble_printer.h` zentral geändert.

---

## Sicherheit

* Port 9100 ist ein ungeschützter Rohdrucker-Port. Das Gerät und der CT221B gehören in ein vertrauenswürdiges
  Heim-/Werkstattnetz, nicht ins Internet.
* Die Weboberfläche ist nicht passwortgeschützt; sie zeigt ebenfalls das WLAN-Passwort nicht an, erlaubt aber
  Änderungen. Zugriff über Router-/Firewall-Regeln einschränken, wenn nötig.
* Das Konfigurations-WLAN `BambuTagger-LabelBuddy` ist WPA2-geschützt (Passwort `987654321`, wie beim BambuTagger-Gateway). Nach der Einrichtung
  ist es nur im Fallback aktiv.

---

## Danksagung / Quellen

* Brother **Raster Command Reference QL-600/QL-710W/QL-720NW** (Version 1.02) für Status- und Rasterprotokoll.
* [`pklaus/brother_ql`](https://github.com/pklaus/brother_ql) für die Medien-/Rasterreferenz.
* BambuTagger/Bambuddy-Labelprinter-Treiber (`brother_ql.py`, `brother_ql_media.py`) als Referenz für die
  QL-600-Clientsequenz und den Statusblock.
* [`gleb64/ct221b-linux-driver`](https://github.com/gleb64/ct221b-linux-driver) und
  [`DFC1990/flutter_label_printer_kit`](https://github.com/DFC1990/flutter_label_printer_kit) für TSPL-Bitmap,
  CT221B-BLE-Service und Status-Frames.
* M5Stack für die Atom-Lite-Dokumentation und Espressif für die ESP32-S3-Dokumentation.

## Lizenz

**GNU Affero General Public License v3.0 (AGPL-3.0)** – siehe [LICENSE](LICENSE).

Das Projekt steht unter der AGPL-3.0 (GNU Affero General Public License, Version 3). Wer eine modifizierte Version
über ein Netzwerk zugänglich macht, muss den Nutzern dieser Version den Quellcode der laufenden Fassung ebenfalls
zur Verfügung stellen (Abschnitt 13 der AGPL). Der Quellcode dieses Projekts liegt unter
<https://github.com/VID-PRO/BambuTagger-LabelBuddy>; die Weboberfläche verlinkt im Footer ebenfalls auf das Repository.
