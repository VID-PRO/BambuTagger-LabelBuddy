<p align="center">
  <img src="Logo/klein.png" alt="BambuTagger" width="220">
</p>

<h1 align="center">BambuTagger-LabelBuddy</h1>

<p align="center">
  <strong>Brother QL-600 (network / TCP 9100) → Bluetooth label printer bridge</strong><br>
  M5Stack Atom Lite (ESP32-PICO-D4) or ESP32-S3 SuperMini · WLAN + Bluetooth · QL-600 emulation · CT221B (BLE/TSPL) · Bixolon SPP-R200II (SPP/ESC-POS, Atom Lite only) · GitHub OTA · web UI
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
  <a href="docs/screenshots/mockup.png"><img src="docs/screenshots/mockup.png" alt="BambuTagger-LabelBuddy mockup: 3D-printed compact enclosure with BambuTagger logo and LabelBuddy lettering" width="760"></a><br>
  <sub><b>Mockup</b> — 3D-printed LabelBuddy enclosure with embossed BambuTagger logo and LabelBuddy lettering.</sub>
</p>

**English** | [Deutsch](README-de.md)

> [!NOTE]
> Independent community project – not an official product of Brother, Clabel, M5Stack or Bambu Lab. Only operate on a trusted LAN.

---

## Screenshots

<table>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/ql.png"><img src="docs/screenshots/ql.png" alt="QL-600 page with the virtual Brother QL-600 tape reported to BambuTagger" width="380"></a><br>
      <sub><b>QL-600</b> – virtual Brother tape reported to BambuTagger/Bambuddy</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/printer.png"><img src="docs/screenshots/printer.png" alt="Bluetooth printer page with target selection, label settings, alignment and Bluetooth" width="380"></a><br>
      <sub><b>Bluetooth printer</b> – target device (CT221B/Bixolon), label, orientation, fitting and connection</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/network.png"><img src="docs/screenshots/network.png" alt="Network page with WiFi status, scan and hostname settings" width="380"></a><br>
      <sub><b>Network</b> – WLAN status, hotspot, scan and hostname</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/firmware.png"><img src="docs/screenshots/firmware.png" alt="Firmware page with system info, memory usage and GitHub one-click OTA" width="380"></a><br>
      <sub><b>Firmware &amp; OTA</b> – device/version, RAM/flash usage and GitHub one-click update</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/guide.png"><img src="docs/screenshots/guide.png" alt="Guide page with BambuTagger setup steps, media table and tips" width="380"></a><br>
      <sub><b>Guide</b> – setup in BambuTagger/Bambuddy, tape table, tips and LED/button explanation</sub>
    </td>
    <td align="center" width="50%"></td>
  </tr>
</table>

The screenshots come from the real web UI on an M5Stack Atom Lite (CT221B-R2RF and Bixolon SPP-R200II).

---

## Quick Start

### 1. Flash firmware

```bash
pip install platformio
# M5Stack Atom Lite (BLE + Bluetooth Classic)
pio run -e atom -t upload --upload-port COM5
# ESP32-S3 SuperMini (BLE only, CT221B only)
pio run -e supermini -t upload --upload-port COM5
```

Or flash a factory image from a GitHub release at address `0x0`: `BambuTagger-LabelBuddy.bin` for the Atom Lite (chip `esp32`) or `BambuTagger-LabelBuddy-S3.bin` for the ESP32-S3 SuperMini (chip `esp32s3`) (see [Flashing](#flashing)).

### 2. Connect to the device

After the first start, the device creates the WLAN **`BambuTagger-LabelBuddy`** (password **`987654321`**). Connect to it and open **http://192.168.4.1/** in a browser. Under **Network**, select your own 2.4 GHz WLAN, save and restart.

### 3. Set up the printer

On the **QL-600** page, select the virtual QL tape (default: **50 mm continuous tape**). On the **Bluetooth printer** page, then select the **target device**:

* **Clabel CT221B** (Bluetooth LE / TSPL): set the label (e.g. 50 × 30 mm, print width 48 mm). The device automatically searches for the CT221B via Bluetooth LE (`CT221B` in the name).
* **Bixolon SPP-R200II** (Bluetooth Classic SPP / ESC/POS, **M5Stack Atom Lite only** – the ESP32-S3 has no Bluetooth Classic): enter the Bluetooth address (printer self-test or device search in the web UI), PIN (default `0000`) and paper type (label mode with gap/black mark or receipt mode for 58 mm continuous paper). After the first label connection, press **Calibrate label** once (the printer feeds 3 labels in the process).

After saving, the device restarts and initializes only the radio stack of the selected target device (NimBLE **or** Bluetooth Classic). On the ESP32-S3 SuperMini only the CT221B (NimBLE/BLE) target is available; the web UI hides the Bixolon option. The status appears in the live status rail.

### 4. Set up BambuTagger / Bambuddy

**Settings → Filament → Label printer:**

- **Printer type:** Brother QL (network)
- **Address:** `bambutagger-labelbuddy.local:9100` or `<device-IP>:9100`
- **Model:** QL-600
- **Loaded tape:** must exactly match the virtual tape on the **QL-600** page

Then trigger **Test print** in BambuTagger/Bambuddy or **Send test label** in the web UI. Details and the tape table are in [Setting up BambuTagger / Bambuddy](#setting-up-bambutagger--bambuddy).

**Project status:** Verified on an M5Stack Atom Lite with **CT221B-R2RF** (BLE connection with MTU 240 / 237 byte payload, test label, QL-600 raster jobs with 50 mm and 38 mm tape as well as 40 × 30 mm target media) and **Bixolon SPP-R200II** (Bluetooth Classic SPP connection, ESC/POS test label, QL-600 raster jobs in label and receipt mode with 57 mm receipt roll). The **ESP32-S3 SuperMini** build (`env:supermini`, BLE/CT221B only) is compile-tested with PlatformIO; hardware verification is still pending. Host unit tests: **455 checks, 0 failures**.

---

## Features


| Area | Details |
| --- | --- |
| **Brother QL-600 emulation** | TCP server on port 9100, 32-byte status block (model code `G` = QL-600, configurable media), raster parser for `ESC i z`, `ESC i a`, `ESC i M`, `ESC i A`, `ESC i K`, `ESC i d`, `ESC i S`, `ESC @`, `M`, `g`, `Z`, `0C`, `1A` |
| **Compression** | TIFF/PackBits (`M 02`) and uncompressed (`M 00`) |
| **Media** | 12, 29, 38, 50, 54, 62 mm continuous tape as well as 29 × 90 mm (DK-11201) and 62 × 29 mm (DK-11209) |
| **Conversion** | 300 dpi → 203 dpi (8 dots/mm), area filter, aspect-ratio preserving, centered, **no upscaling**, max. 48 mm print width |
| **Streaming** | Only the target bitmap is held in RAM (default 48 × 240 bytes = 11.5 kB), no QL page buffers – works without PSRAM on the Atom Lite |
| **Target devices** | Switchable in the web UI: **Clabel CT221B** (Bluetooth LE / TSPL) or **Bixolon SPP-R200II** (Bluetooth Classic SPP / ESC/POS; **M5Stack Atom Lite only**, the ESP32-S3 has no Bluetooth Classic). Switching requires a restart because NimBLE and Bluedroid Classic cannot run simultaneously on the ESP32 |
| **Bluetooth** | CT221B: BLE central (NimBLE), Microchip transparent UART service, MTU negotiation, write without response, automatic reconnect. Bixolon: Bluedroid Classic SPP master, pairing PIN, channel automatic or fixed, device search, automatic reconnect |
| **Bixolon printing** | ESC/POS raster image (`GS v 0`, 203 dpi, 384 dots / 48 mm), source bitmap inverted and centered; label mode (`BS L L`, `CR` feed, calibration `BS L A`) or receipt mode (`BS L R`, `ESC J n` feed in mm) |
| **Multi-page jobs** | Each page is printed individually and acknowledged with a “Printing completed” status |
| **Web interface** | Look &amp; feel like the BambuTagger gateway: sidebar navigation (Overview, Printer, Network, Firmware, Guide), live status rail, large cards, mint accent, BambuTagger logo and favicon; captive portal, WLAN scan, target device selection, status, test print, log, GitHub OTA, reconnect/forget Bluetooth, Bixolon device search and label calibration |
| **Alignment** | Automatic correction of the 90° left rotation from BambuTagger/Bambuddy as well as manual 0°, 90° right, 90° left |
| **Fitting** | Proportional (aspect ratio, no upscaling) or **Fill label** (uses the full usable width and height), with adjustable safety margin (0–5 mm) |
| **Network** | DHCP hostname `bambutagger-labelbuddy`, mDNS (`bambutagger-labelbuddy.local`, `_pdl-datastream._tcp`) in CT221B mode, fallback access point when WLAN is missing. In Bixolon mode, mDNS is disabled due to tight RAM (use the hostname via DHCP/router DNS or the IP address) |
| **GitHub OTA** | Firmware update directly from the latest GitHub release: check version, download `firmware.bin` (Atom Lite) or `firmware-s3.bin` (ESP32-S3 SuperMini) with progress indicator, verify SHA-256 against `firmware.json` / `firmware-s3.json`, write to the OTA slot and restart |
| **Controls** | RGB LED for status, button for BLE reconnect (short press) and factory reset (5 s) |

---

## Architecture

```text
 BambuTagger / Bambuddy / brother_ql
      │  TCP :9100 (Brother-QL raster protocol, 90 bytes/line, 720 pins, 300 dpi)
      ▼
 ┌──────────────────────── M5Stack Atom Lite (ESP32) ─────────────────────────┐
 │  PrintServer task (Core 0)                                                 │
 │    QLStreamParser ──► QLPageConverter ──► 203-dpi bitmap (max. 48 × 250 mm)│
 │                              │                                             │
 │              ┌───────────────┴────────────────┐                            │
 │              ▼ (target device: CT221B)        ▼ (target device: Bixolon)    │
 │      NimBLE BLE central                 Bluedroid Classic SPP master       │
 └──────────────┬────────────────────────────────┬────────────────────────────┘
                ▼                                ▼
        Clabel CT221B                    Bixolon SPP-R200II
        Service 49535343-fe7d-4ae5-…     ESC/POS GS v 0 (203 dpi, 384 dots)
        TSPL BITMAP / PRINT              Label or receipt mode
```

The diagram shows both paths of the Atom Lite; the ESP32-S3 SuperMini build compiles out the Bluedroid Classic/Bixolon branch and only contains the CT221B/NimBLE path.

### Why no PSRAM is needed

The QL raster stream arrives line by line. The converter never stores the QL page, but only keeps the finished
CT221B bitmap (width × height). The QL lines are deskewed as they are received, back-calculated with horizontal mirroring,
downscaled and accumulated into the target lines. The default label (48 × 30 mm) therefore only requires
**11.5 kB**.

### Coordinates and scaling

* The QL-600 has 720 print pins at 300 dpi; the usable width is listed in the tape table (e.g. 554 dots at 50 mm).
* Brother mirrors the image in the raster stream and places it within the 720 pins. The converter reverses that again.
* Physical size is preserved: 300-dpi dots are brought to 203 dpi with a factor of 203.2/300.
* If the motif does not fit the CT221B print area, it is **uniformly reduced** and centered. Small tapes are
  **not** blown up, so that 12 mm designs do not become blurry.
* Example: 50 mm continuous tape, 30 mm label length in BambuTagger → 375 × 240 dots on 384 × 240, 4 dots margin left/right.
* Example: 62 × 29 mm (DK-11209) on 48 × 30 mm → 384 × 150 dots, 0 dots sideways, 45 dots top/bottom.
* 62 mm designs are therefore reduced to the 48 mm print width of the CT221B; the CT221B never prints wider than 48 mm.

### Orientation (90° rotation)

BambuTagger/Bambuddy always draws roll labels in landscape orientation. If the label length is at least as large as the
printable tape width (e.g. 40 mm length on 38 mm tape, 50 mm on 50 mm tape or DK-11201 with 90 mm), the image is
rotated 90° to the left (counterclockwise) before sending. On a real QL, the label is then read across the output
direction; on a fixed label (e.g. 40 × 30 mm), it therefore appears rotated 90° to the left.

The **Orientation** setting in the web UI controls the correction:

| Value | Behavior |
| --- | --- |
| **Automatic (BambuTagger/Bambuddy)** | Rotates the page back 90° clockwise when the raster line count is ≥ printable tape dots (BambuTagger rule). For 50 mm tape with a 30 mm label length (354 < 554), it remains unchanged. |
| **0° – unchanged** | Output the QL raster like a real QL printer (no rotation). |
| **90° right** | Always rotate 90° clockwise. The right choice when a BambuTagger/Bambuddy label comes out rotated 90° to the left despite automatic mode. |
| **90° left** | Always rotate 90° counterclockwise (e.g. for already rotated templates). |

After a rotation, width and height of the motif are swapped before it is fitted into the target media.
A 38 mm job with 400 raster lines (413 × 400 QL dots = 35 × 33.9 mm) is nearly square. On a
40 × 30 mm label, a proportionally fitted square cannot use the full width and height at the same time.

### Fitting and safety margin

* **Proportional (aspect ratio):** Default. Never upscales, only reduces as much as necessary and centers.
  The nearly square 38 mm / 400-line motif with 90° rotation results in about 29 × 30 mm – so plenty of margin remains
  on the left and right.
* **Fill label (width + height):** Scales X and Y independently to the usable area. Thus the same motif uses
  e.g. 38 × 28 mm (with 1 mm safety margin all around) and fills the 40 × 30 mm label almost completely.
  The aspect ratio is deliberately stretched; for strongly deviating formats, a matching template in
  BambuTagger/Bambuddy is the better solution.
* **Safety margin (mm):** Remains free on all four sides. Default 1 mm; for labels where the bottom edge
  is cut off or the label length is tight, use 1.5–2 mm. The CT221B print area is set to 40 × 30 mm by default;
  the margin prevents content from protruding beyond the label edge.

The `fitMode`/`marginMm` setting is applied with **Save & restart**; orientation can be changed
together with fitting and margin on the **Bluetooth printer** page in the **Target media & fitting** card.

---

## Hardware and requirements

* **M5Stack Atom Lite** (ESP32-PICO-D4, 4 MB flash, no PSRAM) — BLE and Bluetooth Classic; required for the Bixolon SPP-R200II
* **or ESP32-S3 SuperMini** (ESP32-S3, 4 MB flash, no PSRAM, native USB) — BLE only; supports the Clabel CT221B, not the Bixolon SPP-R200II (no Bluetooth Classic on the ESP32-S3)
* **Target device:**
  * **Clabel/ChiTeng CT221B** (203 dpi, max. 48 mm print width, Bluetooth LE / TSPL) — Atom Lite and ESP32-S3 SuperMini
  * **Bixolon SPP-R200II** (203 dpi, max. 48 mm print width, Bluetooth Classic SPP / ESC/POS, label or 58 mm receipt paper) — M5Stack Atom Lite only
* USB-C data cable for the Atom Lite / ESP32-S3 SuperMini (power supply + flashing)
* 2.4 GHz WLAN (the ESP32 cannot do 5 GHz WLAN)
* Matching roll, e.g. CT221B 50 × 30 mm gap labels or Bixolon 40 × 30 mm labels / 58 mm continuous paper
* BambuTagger/Bambuddy with label printer support or another QL-600 raster client

### LED states

| LED | Meaning |
| --- | --- |
| Blue/violet pulsing | Setup mode (access point, no WLAN connected) |
| Yellow blinking | Searching for printer / establishing Bluetooth connection |
| Red blinking | Bluetooth error (printer not found/connected) |
| Green breathing | Connected, ready to print |
| Orange blinking | Printer reports no paper / cover open / error (CT221B) |
| Cyan blinking | Print job is being processed |
| Magenta blinking | Test print in progress |
| White blinking (button) | Factory reset countdown |

### Button

* **Short press:** Disconnect and re-establish the Bluetooth connection (BLE for CT221B or SPP for Bixolon on the Atom Lite).
* **Hold for 5 seconds:** Delete configuration (WLAN, Bluetooth addresses, print parameters) and restart → setup mode.
* **Pins:** Atom Lite RGB LED GPIO 27, button GPIO 39. ESP32-S3 SuperMini onboard WS2812 RGB LED GPIO 48, BOOT button GPIO 0. Board clones can override them with `-DLABELBUDDY_LED_PIN=...` and `-DLABELBUDDY_BUTTON_PIN=...` build flags.

---

## Flashing

### With PlatformIO (recommended)

Requirements: [PlatformIO](https://platformio.org/) (VS Code extension or CLI).

```bash
# M5Stack Atom Lite (ESP32-PICO-D4)
pio run -e atom -t upload
# ESP32-S3 SuperMini
pio run -e supermini -t upload
```

Alternatively with an explicit port:

```bash
pio run -e atom -t upload --upload-port COM5
pio run -e supermini -t upload --upload-port COM5
```

The Atom Lite is detected via its USB serial bridge, the ESP32-S3 SuperMini via its native USB CDC interface (hold
BOOT/GPIO0 while plugging in USB if the SuperMini does not appear). The project is pinned to `espressif32@6.8.0`
(Arduino Core 2.0.x), `NimBLE-Arduino 1.4.3` and `ArduinoJson 6.21.5`; the RGB LED is driven directly via a
permanently configured RMT channel. Both builds use the partition table `partitions_labelbuddy.csv`
(two 2.03 MB app slots of 2,031,616 bytes each + 64 kB reserve, NVS/OTA as usual) and fit into 4 MB flash.
The Atom Lite build contains the combined NimBLE/Bluedroid Classic firmware (~2.03 MB); the ESP32-S3 SuperMini
build compiles the Classic SPP path out and is significantly smaller (~1.3 MB).

> **One-time USB/factory flash from v1.4.0 (Atom Lite):** The older `min_spiffs.csv` only has 1,966,080-byte app slots; the
> combined Atom Lite firmware (approx. 2.02 MB) is larger. Therefore v1.4.0 must be flashed once via USB (`pio run -e atom -t upload`)
> or with the factory image `BambuTagger-LabelBuddy.bin` starting at address `0x0`. After that,
> GitHub OTA works normally again because the new partition table has been flashed as well.

Finished binaries are located under the following paths after the build:

```text
.pio/build/atom/firmware.bin          (Atom Lite app, from 0x10000)
.pio/build/atom/bootloader.bin        (Atom Lite bootloader, from 0x1000)
.pio/build/atom/partitions.bin        (partition table, from 0x8000)
.pio/build/supermini/firmware.bin     (ESP32-S3 SuperMini app, from 0x10000)
.pio/build/supermini/bootloader.bin   (ESP32-S3 SuperMini bootloader, from 0x0)
.pio/build/supermini/partitions.bin   (partition table, from 0x8000)
```

### GitHub release (GitHub Action)

The action [`.github/workflows/release.yml`](.github/workflows/release.yml) builds and publishes the firmware
automatically for every **published GitHub release**:

1. Create and publish a release with a semantic tag on GitHub, e.g. **`v1.0.0`**
   (scheme `vX.Y.Z`; the firmware adopts the version without `v`, i.e. `1.0.0`).
2. The action runs automatically and performs:
   * Host unit tests (`455 checks, 0 failures`)
   * Check whether logos/favicons in `src/web_assets.*` are up to date
   * Firmware builds for `m5stack-atom` (`env:atom`) and `esp32-s3-supermini` (`env:supermini`) including version stamp from the tag (`scripts/version.py` → `src/build_version.h`)
   * Factory images, app images and OTA manifests for both variants (version, size and SHA-256 each)
   * Attach the files to the release
3. The release then has the following attached:

| File | Target | Content | Flash address |
| --- | --- | --- | --- |
| `BambuTagger-LabelBuddy.bin` | M5Stack Atom Lite | Factory image: bootloader + partition table + `boot_app0` + app | `0x0` |
| `firmware.bin` | M5Stack Atom Lite | App image only (GitHub OTA and manual flashing) | `0x10000` |
| `firmware.json` | M5Stack Atom Lite | OTA manifest: version, file size and SHA-256 of `firmware.bin` | – |
| `BambuTagger-LabelBuddy-S3.bin` | ESP32-S3 SuperMini | Factory image: bootloader + partition table + `boot_app0` + app | `0x0` |
| `firmware-s3.bin` | ESP32-S3 SuperMini | App image only (GitHub OTA and manual flashing) | `0x10000` |
| `firmware-s3.json` | ESP32-S3 SuperMini | OTA manifest: version, file size and SHA-256 of `firmware-s3.bin` | – |
| `SHA256SUMS.txt` | both | SHA-256 checksums of all release files | – |

Flash the factory image with esptool (e.g. in the download folder):

```bash
python -m esptool --chip esp32 write-flash 0x0 BambuTagger-LabelBuddy.bin
python -m esptool --chip esp32s3 write-flash 0x0 BambuTagger-LabelBuddy-S3.bin
```

The action can also be started manually via **Actions → Release Firmware → Run workflow**. Then no
release is modified; the files are available for download as the workflow artifact `BambuTagger-LabelBuddy-firmware`.
Locally, the version for a build can be set via the environment variable:

```bash
LABELBUDDY_VERSION=v1.2.3 pio run -e atom
LABELBUDDY_VERSION=v1.2.3 pio run -e supermini
```

Without a tag/environment variable, a local build reports `0.0.0-dev`.

### GitHub OTA (firmware update from the web interface)

The firmware can update itself directly from the latest **published GitHub release** – without a USB cable and
without PlatformIO. Each build uses its own asset pair in the release, so the Atom Lite and ESP32-S3 SuperMini
can never install each other's firmware:

| Build | Manifest | App image |
| --- | --- | --- |
| M5Stack Atom Lite (`env:atom`) | `firmware.json` | `firmware.bin` |
| ESP32-S3 SuperMini (`env:supermini`) | `firmware-s3.json` | `firmware-s3.bin` |

The web interface provides the **Firmware update (GitHub)** card for this:

1. **Check for update** downloads the build's manifest via the stable GitHub release URL
   `https://github.com/VID-PRO/BambuTagger-LabelBuddy/releases/latest/download/firmware.json` (Atom Lite) or
   `…/firmware-s3.json` (ESP32-S3 SuperMini) (no API token, no API rate limit, no large release JSON on the device)
   and compares the version with the installed firmware (`LABELBUDDY_VERSION`).
2. **Update to vX.Y.Z** downloads the matching app image (`firmware.bin` or `firmware-s3.bin`) via
   `…/releases/latest/download/<file>` (app image only) into the inactive OTA slot, calculates the SHA-256 checksum
   during the download and compares it with the manifest.
3. Only if size, checksum and the manifest's `file` field match exactly is the image marked bootable with
   `Update.end(true)` and the device restarts. On any error (abort, hash mismatch, flash error), the OTA slot is
   discarded and the previous firmware keeps running.

Requirements and behavior:

* The device must be in **WLAN (STA) with internet access**; OTA is not possible in the pure configuration AP.
* The release must have been built with the release workflow and contain the matching manifest + app image
  (`firmware.json` + `firmware.bin`, or `firmware-s3.json` + `firmware-s3.bin`).
  As long as there is no published release (or no manifest in it), the check reports
  “No GitHub release or no firmware.json found (HTTP 404)” (the S3 build looks for `firmware-s3.json`).
* Both variants use the partition table `partitions_labelbuddy.csv` with two 2,031,616-byte app slots. The Atom Lite
  build contains the combined NimBLE/Bluedroid Classic firmware; the S3 build compiles the Classic path out and is
  significantly smaller. An OTA update from an older Atom Lite version with `min_spiffs.csv`
  (1,966,080 bytes per slot) is not possible due to size → flash once via USB/factory image.
* During search/download/installation, the print service pauses and the active Bluetooth connection is disconnected
  (frees RAM for TLS). In **CT221B mode**, BLE remains active during an update check and is only disconnected for the
  download; in **Bixolon mode (Atom Lite only)**, Bluedroid Classic is shut down before TLS access and the BT memory
  is freed. After an update check in this mode, the device briefly restarts (the result remains visible in RTC memory),
  and for the actual update the restart occurs into the new firmware. Bluetooth is then automatically re-established.
  Saving configuration, test print and manual restart are locked during this time.
* Progress (percentage bar) and status message are updated every 2 s via `/api/status`; after a
  successful update, the page reloads automatically and shows the new version.
* API endpoints: `POST /api/ota/check` and `POST /api/ota/update` (only with WLAN connection and no running print job).
* Integrity: The manifest comes from GitHub via HTTPS; the ESP32 TLS connection currently does not verify the server
  certificate (`setInsecure()`); the actual protection against transmission errors is the SHA-256 check against the
  variant manifest from the same release. There is no cryptographic signature of the firmware – a compromised
  GitHub account could publish a different image.

### Initial setup

1. Power the Atom Lite or ESP32-S3 SuperMini via USB. On first start there is no WLAN data → it opens the access point.
2. Connect with smartphone/PC:
   * **SSID:** `BambuTagger-LabelBuddy`
   * **Password:** `987654321` (as with the BambuTagger gateway)
   * **Website:** `http://192.168.4.1/` (the captive portal usually opens automatically)
3. In the web interface, select the WLAN (2.4 GHz!), enter the password, check the settings and click **Save & restart**.
4. After the restart, the device connects to the WLAN and registers with the DHCP server using the hostname
   `bambutagger-labelbuddy` (visible in the router). The IP address is then shown in the web interface, in the router
   or in the serial log (115200 baud); mDNS runs under `bambutagger-labelbuddy.local`.
5. If the WLAN connection fails, the access point `BambuTagger-LabelBuddy` automatically starts again after 15 seconds
   (the connection attempt continues in the background).

> The setup WLAN is WPA2-protected, but the web interface itself has no login. Only use it on your own LAN.

---

## Setting up BambuTagger / Bambuddy

**Settings → Filament → Label printer** (label depends on the version):

| Field | Value |
| --- | --- |
| **Printer type** | Brother QL (network) |
| **Address** | `<device-IP>:9100`, e.g. `192.168.1.50:9100` (or `bambutagger-labelbuddy.local:9100` if mDNS resolves) |
| **Model** | **QL-600** |
| **Loaded tape** | Must correspond **exactly** to the virtual tape in the BambuTagger-LabelBuddy web interface |

Then trigger **Test print** in BambuTagger/Bambuddy or press **Send test label** directly in the
BambuTagger-LabelBuddy web interface.

### Virtual tape ↔ actual label

The **virtual tape** determines what BambuTagger/Bambuddy displays as inserted QL tape and which
size the labels have in the software. The **target media settings** (roll width, print width, label height)
determine what the connected printer (CT221B or Bixolon SPP-R200II) actually prints on. Both are independent:

| Virtual QL tape | BambuTagger/Bambuddy “Loaded tape” | Typical target media | Result |
| --- | --- | --- | --- |
| 50 mm continuous tape | 50 mm continuous (DK-22223) | 50 × 30 mm | Recommended. With a 30 mm label length in BambuTagger, almost exactly 48 × 30 mm |
| 62 × 29 mm | 62 × 29 mm die-cut (DK-11209) | 50 × 30 mm | 58.9 × 22.9 mm motif is reduced to 48 × 18.7 mm and centered |
| 62 mm continuous tape | 62 mm continuous | 50 × 30 mm | Motif is reduced to 48 mm width |
| 29 × 90 mm | 29 × 90 mm die-cut (DK-11201) | 50 × 30 mm | 25.9 × 83.9 mm → 8.7 × 28 mm, very small; only useful with a matching target |
| 38 / 29 / 12 mm | Matching continuous tape | 50 × 30 mm | Remains physically small and is printed centered (no upscaling) |

**Important:** If BambuTagger/Bambuddy reports “The printer has … tape loaded, the settings say …”, the
virtual tape in the web interface differs from “Loaded tape” in the software. Simply align them.

**Recommendation for getting started:** Virtual tape **50 mm continuous tape**, CT221B **50 / 48 / 30 mm**, gap **2 mm**,
media setup on. Use a roll with 30 mm length (e.g. 50 × 30 mm) in BambuTagger/Bambuddy.

### Setting up Bixolon SPP-R200II

1. On the **Bluetooth printer** page, select **Bixolon SPP-R200II – Bluetooth Classic SPP / ESC/POS** as the target device. This target is available on the M5Stack Atom Lite only; the ESP32-S3 SuperMini has no Bluetooth Classic and does not offer it.
2. Enter the Bluetooth address. It is shown in the printer's self-test (Bluetooth BD address) or can be determined via
   **Search Bluetooth devices** in the web interface; clicking a result adopts the address.
   The pairing PIN is `0000` by default (adjustable), SPP channel `0` determines the channel automatically via SDP.
3. Select the paper type:
   * **Gap labels** or **black mark** → label mode. Roll width e.g. `58 mm`, print width e.g. `48 mm`
     (max. 48 mm), label height e.g. `30 mm`. After saving/restarting and connecting, press **Calibrate label**
     once – the SPP-R200II feeds 3 labels in the process and stores the gap detection. Alternatively, put the printer into
     label mode beforehand via its button/utility and calibrate it.
   * **Continuous / receipt** → receipt mode for 57/58 mm continuous paper (e.g. roll width `57 mm`, print width `48 mm`,
     label height `30 mm`). The label height determines the image height; after
     printing, the paper is advanced by the configured **millimeters** (default 3 mm, `ESC J 24`).
4. **Save & restart**. The Atom Lite now initializes Bluetooth Classic (SPP master) instead of BLE and connects
   automatically to the Bixolon. The test print sends a 40 × 30 mm raster image in ESC/POS format; the bitmap is
   centered within the 48 mm print width (384 dots).

---

## Web interface

The page is reachable at `http://<device-IP>/`, works without external resources and follows the
look &amp; feel of the **BambuTagger gateway**: dark surfaces, mint accent, sidebar with logo and navigation, large
hero headings, cards with eyebrow/title and a live status rail on the right (hidden on narrow screens).
Logo and favicon are embedded directly into the firmware (`Logo/bambutagger.png` for the sidebar,
`Logo/favicon.svg`, `Logo/favicon.ico`, `Logo/klein.png`).

| Page | Content |
| --- | --- |
| **Overview** | Hero with bridge status, counters (jobs, labels, errors, uptime), QL-600 address with copy button, last print/conversion, test label button, live log |
| **QL-600** | Virtual QL-600 tape (media reported to BambuTagger/Bambuddy), printer address, job/label counters |
| **Bluetooth printer** | Target device (CT221B / Bixolon SPP-R200II), target media (width/height/gap/density/speed), orientation, fitting, safety margin, media setup, Bluetooth connection; for CT221B BLE filter/address, for Bixolon Bluetooth Classic address, PIN, SPP channel, feed, device search and label calibration |
| **Network** | Current WLAN/hotspot status, WLAN scan, SSID/password, hostname, open WLAN |
| **Firmware** | Device &amp; version, RAM/flash usage, GitHub OTA with progress bar and status, restart |
| **Guide** | BambuTagger/Bambuddy setup, tape table, tips on orientation/fitting, LED and button explanation |

Changes to WLAN, tape, label, orientation/fitting and Bluetooth are applied with **Save &amp; restart**
(on the Network and Printer pages).

* **Printer & connection:** Target device selection; for CT221B BLE status, device name, address, RSSI, MTU, battery level
  (if reported), label status, buttons **Reconnect** / **Forget BLE address**; for Bixolon
  SPP status, address, mode, **Search Bluetooth devices**, **Reconnect**, **Calibrate label**.
* **QL-600 emulation:** Current virtual tape, ready-to-copy printer address, active TCP connection,
  counters (jobs, labels, errors), last conversion, last message.
* **Test print & log:** **Send test label** directly prints a test pattern in the format of the selected target device
  (CT221B: TSPL; Bixolon: ESC/POS raster, border/text/bars/diagonals). This allows checking the Bluetooth path
  independently of BambuTagger. The log shows status queries, prints, conversion values and errors.
* **Setup:** WLAN, target device, virtual tape, target media, Bluetooth parameters. Changes only become active with
  **Save & restart**.

### Configuration fields

| Field | Default | Meaning |
| --- | --- | --- |
| WLAN name / password | – | 2.4 GHz network. Leave password empty = keep stored password; “Open WLAN” deletes it |
| Hostname | `bambutagger-labelbuddy` | mDNS name (lowercase letters, digits, hyphen) |
| Virtual tape | `50` | QL media reported by the proxy (12, 29, 38, 50, 54, 62, 29x90, 62x29) |
| Roll width | `50 mm` | Physical width of the CT221B roll; TSPL `SIZE` width |
| Print width | `48 mm` | Printable width; corresponds to bytes per bitmap line (1 byte = 8 dots). Max. 48 |
| Label height | `30 mm` | Label length; bitmap height = height × 8 lines |
| Gap | `2 mm` | Spacing for gap/black mark labels |
| Media type | Gap | Gap labels, black mark or continuous |
| Density | `8` | TSPL `DENSITY` 0–15. Lower (e.g. 0–4) if printing is too dark or heat builds up |
| Speed | `3` | TSPL `SPEED` 1–12 |
| Orientation | Automatic | `Automatic` (BambuTagger rule), `0°` (QL raster unchanged), `90° right`, `90° left` |
| Fitting | Proportional | `Proportional` (aspect ratio, no upscaling) or `Fill label` (width + height) |
| Safety margin | `1 mm` | Clearance on all sides (0–5 mm), prevents overflow beyond the label edge |
| Send media setup | on | Sends `SIZE`, `GAP`/`BLINE`, `DIRECTION`, `REFERENCE`, `OFFSET` (like the Clabel app). Turn off on feed/jam problems |
| Device name filter | `CT221B` | Substring that must appear in the BLE device name (CT221B only) |
| BLE address | automatic | Stored after the first connection. Empty = scan again on every start (CT221B only) |
| Target device | CT221B | `Clabel CT221B` (BLE/TSPL) or `Bixolon SPP-R200II` (Bluetooth Classic SPP/ESC/POS) |
| Bixolon address | – | Bluetooth Classic address `aa:bb:cc:dd:ee:ff` of the SPP-R200II |
| Pairing PIN | `0000` | PIN for Classic Bluetooth pairing |
| SPP channel | `0` | `0` = determine automatically via SDP, otherwise fixed channel 1–30 |
| Feed after print | `3 mm` | Receipt mode: paper feed after each raster image in mm (0–31, implemented as `ESC J n` with 0.125 mm steps) |

---

## Technical details

### Brother QL-600 side (TCP 9100)

The proxy behaves like a QL-600 with the selected media:

* **Status response (32 bytes):** `80 20 42 34 47 30 00 00 [err1] [err2] <width> <media type 0A/0B> 00 00 03 00 00 <length> <status type> 00 ...`
  * `47` = model code `G` (QL-600)
  * Media type `0A` = continuous tape, `0B` = die-cut
  * Status type `00` = response to query, `01` = printing completed, `02` = error
  * Error bits: among others `err1 Bit 0` = no media, `err1 Bit 5` = printer off, `err2 Bit 2` = communication error,
    `err2 Bit 4` = cover open
* **Status before printing:** If the target device (CT221B via BLE or Bixolon via SPP) is not connected, the proxy reports
  “Printer turned off” + “Communication error”. BambuTagger/Bambuddy then aborts before sending, instead of sending
  a job into the void.
* **After each page:** Status `Printing completed`; BambuTagger/Bambuddy counts the confirmed labels.
* **Multi-page jobs:** Each page is converted, printed and acknowledged individually.

Supported commands: `ESC @`, `ESC i S`, `ESC i a`, `ESC i z`, `ESC i M`, `ESC i A`, `ESC i K`, `ESC i d`,
`ESC i !`, `ESC i B`, `M`, `g`, `Z`, `FF (0C)`, `SUB (1A)`; `00` invalidate bytes and unknown commands are ignored.
High-resolution 600-dpi feed (`ESC i K` bit 6) is taken into account during scaling. Color (2-color)
and cutter mechanisms are not supported (neither CT221B nor SPP-R200II has a cutter).

### CT221B side (BLE → TSPL)

The CT221B speaks TSPL (203 dpi). The following is sent per label:

```text
SIZE 50 mm,30 mm                 (only with media setup)
GAP 2 mm,0 mm                    (or BLINE ... / GAP 0 mm,0 mm)
DIRECTION 0,0
REFERENCE 0,0
DENSITY 8
OFFSET 0 mm
SPEED 3
CLS
BITMAP 0,0,48,240,1,<48 × 240 bytes binary data>
PRINT 1,1
```

* **BITMAP width in bytes:** The CT221B firmware expects bytes at this position, not dots – one byte
  corresponds to 8 dots = 1 mm. 48 bytes = 384 dots = 48 mm. This matches the vendor driver and the
  Android/iOS reference.
* **Bit weighting:** `0` = black, `1` = white. The bitmap is prefilled with `0xFF` and only cleared at black positions.
* **Without media setup:** Only `DENSITY`, `SPEED`, `CLS`, `BITMAP`, `PRINT` (like the Linux CUPS driver). The CT221B
  then uses its last calibrated label length. To recalibrate: turn on the printer and press the power button twice.
* **BLE service:** `49535343-fe7d-4ae5-8fa9-9fafd205e455`; write `…-8841-43f4-a8d4-ecbe34729bb3` (fallback `…-aca3-481c-91ec-d85e28a60318`),
  notify `…-1e4d-4bd9-ba61-23c647249616`. After connecting, the Clabel handshake `DD 00 05 04 00 00 E5 DD`
  and a status query `DD 00 05 03 00 00 E5 DD` are sent. Status/battery frames are evaluated passively.
* **MTU:** The device requests 247 bytes; usable is `MTU − 3` (max. 244) per write without response.
  With a smaller MTU, data is automatically split into smaller chunks; printing then takes longer.

### Bixolon SPP-R200II (Bluetooth Classic SPP → ESC/POS)

The SPP-R200II is controlled as an **SPP master** via Bluedroid Classic. Since the ESP32 cannot run NimBLE and Bluedroid Classic
simultaneously, exactly one radio stack is initialized per start (`printerType`):
CT221B → NimBLE in BLE mode; Bixolon → Bluedroid Classic in **classic-only mode** (the BLE controller memory is
released beforehand). The SPP-R200II prints at 203 dpi and max. 48 mm width (384 dots).

Per label, an ESC/POS raster image is sent:

```text
GS v 0 0 48 0 <rowsL> <rowsH>      (1D 76 30 00 30 00 ...)
<48 bytes per line, 1 = black, 0 = white>
Initialize:     ESC @ (1B 40) before every print – clears the print buffer and sets the
                default mode (receipt). BS L R is deliberately NOT sent because it is
                invalid in receipt mode and characters would otherwise end up in the buffer
                (GS v 0 would then print the raster data as text).
Label mode:     ESC @ + BS L L (1B 40 08 4C 4C), after the image CR (0D)
Receipt mode:   only ESC @, after the image ESC J n (1B 4A n, 0.125 mm dots)
Calibrate:      ESC @ + BS L L + BS L A (1B 40 08 4C 4C 08 4C 41) – feeds 3 labels
```

* **Bit weighting:** The QL converter bitmap uses `0` = black, `1` = white; for ESC/POS every bit is inverted
  (`1` = black). The lines are centered on 384 dots (48 bytes), even if the configured print width
  is narrower (e.g. 40 mm = 320 dots → 32 dots white margin left/right).
* **Large heights:** `GS v 0` allows max. 1662 lines per block; the firmware automatically splits larger images into
  blocks of 1600 lines and streams the data without a complete copy in RAM.
* **Streaming (0°/Auto without 90° rotation):** The QL converter sends each finished output line directly into the
  ESC/POS raster stream, instead of buffering the 9.6 kB target bitmap (40 × 240 bytes). This keeps the heap free
  even with consecutive jobs. With 90° rotation, a bitmap is still required (more RAM).
* **Label mode (gap/black mark):** Before every print, `ESC @` + `BS L L` is sent (resets the buffer and switches to
  label mode); after every image, `CR`, which according to the Bixolon command set advances to the next print position
  (next label). After switching to label mode for the first time, calibrate once (`BS L A`) so that the reflective
  sensor reliably detects the label gap; the web interface offers **Calibrate label** for this (only with gap/black mark).
* **Receipt mode (continuous / receipt):** Before every print, `ESC @` is sufficient (default mode is receipt;
  `BS L R` is invalid there and would pollute the buffer); after every image, `ESC J n` (print and advance n dots,
  0.125 mm per dot) with the configured feed in mm (default 3 mm = 24 dots). The
  label height determines the height of the raster image.
* **Pairing:** Pairing PIN is set via `BluetoothSerial::setPin()` (default `0000`); SPP channel `0` determines
  the channel via SDP; alternatively a fixed channel 1–30. The address is stored in the configuration.
* **Memory:** Bluedroid Classic + WLAN leave only about 27 kB free heap on the Atom Lite (after connection).
  Therefore the web UI JSON documents are small (4 kB), the log ring buffer is kept small, mDNS is disabled in Bixolon mode,
  the RGB LED is driven via a permanently configured RMT channel, and before every OTA operation
  Bluetooth including controller memory is released. The QL converter calculates horizontal spans without additional
  buffers and frees its page buffers after every print.

### Data flow and threads

* **loop task (Core 1):** Web interface, WLAN/mDNS/DNS, LED, button.
* **PrintServer task (Core 0):** TCP accept, QL parser, converter, Bluetooth connection (NimBLE or SPP),
  write operations, Bixolon device search/calibration.
* **Bluetooth host/controller tasks:** NimBLE (CT221B) or Bluedroid Classic (Bixolon); events/callbacks
  update the shared status under a mutex.
* **OTA task:** Only created after pausing the print task and (in Bixolon mode) releasing BT memory;
  afterwards sufficient heap is available for TLS/download.
* A print job intentionally blocks the PrintServer task (like a real printer with one job at a time).
  The web interface and status queries remain reachable.

---

## Protocol test without BambuTagger

Using the web interface:

1. Press **Send test label** → the selected target device (CT221B or Bixolon SPP-R200II) must print an upright,
   non-mirrored test pattern.
2. Trigger **Test print** in BambuTagger/Bambuddy → status must report “Test label sent. Printer answered: 50 mm continuous tape” (or similar).

A Python simulator that sends a real QL-600 job (as generated by Bambuddy) to the proxy is included in
[`tools/send_test_job.py`](tools/send_test_job.py) (requires Python 3; optionally Pillow for custom images).

---

## Testing / developing yourself

### Host tests of the protocol core

The core (`src/ql_protocol.cpp`, `src/bixolon_protocol.cpp`) does not depend on Arduino. The tests check status bytes,
PackBits, parser fragmentation, two pages, 600-dpi feed, incomplete pages, centering/scaling
for all tape types, the TSPL headers as well as the ESC/POS raster headers, bit inversion, centering on 384 dots,
label/receipt footers and Bixolon mode/calibration commands.

```bash
# Linux/macOS
g++ -std=c++17 -Wall -Wextra -Werror -Isrc test/test_core.cpp src/ql_protocol.cpp src/bixolon_protocol.cpp -o test_core && ./test_core

# Windows with Visual Studio Build Tools
cl /nologo /std:c++17 /EHsc /W3 /I src test\test_core.cpp src\ql_protocol.cpp src\bixolon_protocol.cpp /Fe:test_core.exe && test_core.exe
```

Expected output: `455 checks, 0 failures` (as of this project).

### Building firmware

```bash
pio run -e atom
```

---

## Project structure

```text
platformio.ini              PlatformIO environments: env:atom (Atom Lite) and env:supermini (ESP32-S3 SuperMini)
partitions_labelbuddy.csv   Partition table: two 2.03 MB OTA slots (both board variants)
src/
  board.h                   Board selection: Classic-BT flag, LED/button pins, OTA asset names
  main.cpp                  Setup, loop, RGB LED, button, factory reset
  config.h/.cpp             Configuration (NVS/Preferences), validation
  network.h/.cpp            WLAN STA, fallback AP, captive portal DNS, mDNS
  web_ui.h/.cpp             HTTP API and web server
  web_page.h                embedded web interface (HTML/CSS/JS, German; card layout)
  web_assets.h/.cpp         embedded BambuTagger logo and favicons (PROGMEM, generated)
  ble_printer.h/.cpp        NimBLE central for CT221B, scan/connect, BLE writes, notifications
  bixolon_printer.h/.cpp    Bluedroid Classic SPP master; compiled to safe no-op stubs on ESP32-S3
  bixolon_protocol.h/.cpp   ESC/POS raster headers/lines/footers and Bixolon commands (Arduino-free)
  print_server.h/.cpp       TCP port 9100, QL handler, target device dispatch, status, test print
  ota.h/.cpp                GitHub release OTA: manifest, SHA-256, Update.h, progress, Bixolon check
  ql_protocol.h/.cpp        QL raster parser, tape table, converter, TSPL builder (Arduino-free)
  test_pattern.h/.cpp       Test label (bitmap)
  app_state.h/.cpp          shared status (incl. OTA), RTC persistence, log ring buffer
  version.h                 Version fallback (build_version.h is generated)
  LED RMT driver            in main.cpp (WS2812/SK6812 directly via RMT, without Adafruit NeoPixel)
scripts/version.py          PlatformIO extra script: version from release tag/Git tag
scripts/make_manifest.py    generates dist/firmware.json (Atom) or dist/firmware-s3.json (S3) for OTA
.github/workflows/release.yml  GitHub Action: tests, builds both boards, factory images, OTA manifests, release attachment
test/test_core.cpp          Host unit tests (incl. orientation/scaling)
tools/send_test_job.py      send QL-600 test job via TCP
tools/embed_assets.py       embed logos/favicons from Logo/ into src/web_assets.*
docs/PROTOCOL.md            more detailed protocol notes
```

Changed logo or favicon? Replace the files in `Logo/` and run `python tools/embed_assets.py`; then rebuild.

---

## Troubleshooting

| Symptom | Cause / solution |
| --- | --- |
| Website not reachable | After flashing, connect to `BambuTagger-LabelBuddy` / `bambutagger-labelbuddy` and open `http://192.168.4.1/`. After WLAN connection, look up the IP in the router; try `bambutagger-labelbuddy.local`. 5 GHz WLAN is not supported. |
| BambuTagger reports “Label printer not reachable” | Wrong IP/port, different WLAN, port 9100 blocked. Compare the IP in the web interface with the address in BambuTagger. |
| “Printer reports: printer turned off, communication error” | The device has no BLE connection to the CT221B. Turn on the CT221B, bring it within range, web interface → **Reconnect** or **Forget BLE address**. Check the log: “CT221B not found” → adjust the name filter. |
| “The printer has … tape loaded, the settings say …” | Virtual tape on the QL-600 page ≠ “Loaded tape” in BambuTagger/Bambuddy. Set both to the same value. |
| “The label printer did not confirm all labels” | BLE transmission was interrupted or too slow. Reduce distance, reduce interference sources (USB 3.0, many WLAN clients), inspect the log. With a very small MTU, a label takes longer. |
| Label is printed crooked/shifted/too long | `SIZE`/`GAP` does not match the inserted roll → turn off **Send media setup**, recalibrate the CT221B by double-clicking power. Check roll width/print width/height/gap. |
| Feed stops in the middle of a label / jam | Density too high (thermal protection) → lower density to 0–4. Disable `SIZE/GAP` setup. |
| Print is faint | Increase density (e.g. 10–12), but not above 15; use fresh thermal paper. |
| Label is rotated 90° to the left | BambuTagger/Bambuddy rotated the landscape label 90° to the left before sending. In the web interface under **Bluetooth printer → Orientation**, select `90° right (clockwise)` (or `Automatic` if the raster line count is ≥ printable tape dots). Then print again. |
| Motif does not use the label width / protrudes at the bottom | The QL motif is often nearly square (e.g. 35 × 33.9 mm with 38 mm tape and 400 lines) and is proportionally fitted to 29 × 30 mm. Select **Fitting → Fill label** and **safety margin 1–2 mm** so that it fills the usable width/height and remains within the label. Alternatively, use a template/length with a matching aspect ratio (e.g. 40 × 30 mm) in BambuTagger/Bambuddy. |
| Print is mirrored or upside down | Should not happen; check the test label. If the test label is correct, it is due to the QL orientation of the software. Please report log/issue with tape and target size. |
| `CT221B not found` | The CT221B must be switched on and **not** connected to another device (e.g. phone app). Only one BLE central at a time. Set the filter to `CT221B`, forget the address and search again. |
| Bixolon SPP-R200II does not connect | Set target device to Bixolon, check the address (self-test: Bluetooth BD address or **Search Bluetooth devices**), PIN (default `0000`) and channel (usually `0` = automatic). Printer switched on, paired/not connected to another device and within range? If necessary, **Reconnect**. |
| Bixolon prints empty/shifted labels or feed is wrong | In label mode, run **Calibrate label** once (3 labels are fed) and use gap labels; in receipt mode, select **Continuous / receipt** and adjust the feed in mm. Check roll width/print width/height (max. 48 mm print width, 203 dpi). |
| Bixolon mode: web interface responds sluggishly | Bluedroid Classic uses a lot of RAM; during connection setup/device search or OTA, the page may briefly be unreachable. Reload after a few seconds. |
| First print after boot fails | The first BLE scan takes about 4–5 s. After booting, wait briefly until the LED is green or the web interface shows “Connected”. |
| Test label prints, but BambuTagger does not | Then the BLE path works; the problem is with TCP/tape settings. Align the virtual tape and BambuTagger media, check IP/port. |
| Bixolon target is missing on the ESP32-S3 SuperMini | Expected: the ESP32-S3 has no Bluetooth Classic. Use the Clabel CT221B with the ESP32-S3 SuperMini or an M5Stack Atom Lite for the Bixolon SPP-R200II. |
| ESP32-S3 SuperMini not detected for USB flashing | Hold the BOOT button (GPIO0) while connecting USB to enter download mode and use a data-capable USB-C cable. The board appears as a native USB CDC port. |
| No access to `bambutagger-labelbuddy.local` | mDNS is not resolved by all systems. Use the IP address. |
| OTA: “No GitHub release or no firmware.json / firmware-s3.json found (HTTP 404)” | There is no published release yet, or the release is missing the matching manifest/app pair (`firmware.json`/`firmware.bin` for Atom Lite, `firmware-s3.json`/`firmware-s3.bin` for ESP32-S3 SuperMini). Create and publish a release with tag `vX.Y.Z`; the release action must attach the files. |
| OTA: “firmware.json not readable” / “firmware-s3.json not readable” or “Download failed (HTTP 5xx)” | Manifest/asset incomplete or GitHub currently unreachable. Check the release and restart the update; the old firmware remains active in every error case. |
| OTA: hash error | A new release was published between manifest and firmware download, or the download was incomplete. Search and install again. |
| OTA button grayed out / “During a print job…” | A print or test job, or another OTA, is currently running. Wait until the card shows “Ready to print” and try again. |

---

## Limitations

* Max. **48 mm** print width (384 dots) and 203 dpi with CT221B and Bixolon SPP-R200II; 62 mm QL designs are reduced.
* No cutting (neither CT221B nor SPP-R200II has a cutter); QL cut commands are ignored.
* No 2-color printing, no ESC/P text mode, no P-touch template mode.
* CT221B (BLE/NimBLE) and Bixolon (Bluetooth Classic/Bluedroid) are mutually exclusive per start; switching requires a restart. The **ESP32-S3 SuperMini** has no Bluetooth Classic and therefore supports **only the CT221B**; the Bixolon SPP-R200II requires an M5Stack Atom Lite.
* Only one TCP client at a time (like a real QL-600); further connections wait in the queue.
* The first BLE connection setup can take a few seconds; with a very long label height (up to 250 mm), correspondingly
  longer for the BLE transmission.
* No authentication on port 9100 or the web interface.
* GitHub OTA verifies the SHA-256 checksum against the variant manifest (`firmware.json` / `firmware-s3.json`) from the release, but not the TLS certificate chain
  of the GitHub server and has no cryptographic signature of its own (see the GitHub OTA section).
* The complete path (TCP status, QL raster parser, converter, BLE transmission, test label) was verified on an
  M5Stack Atom Lite with a CT221B-R2RF. Integration into a specific BambuTagger/Bambuddy instance
  and other CT221B firmware versions may differ. If your CT221B in BLE mode requires different service UUIDs or
  different timing, the constants are centrally defined in `src/ble_printer.h`.

---

## Security

* Port 9100 is an unprotected raw printer port. The device and the CT221B belong in a trusted
  home/workshop network, not on the internet.
* The web interface is not password-protected; it also does not display the WLAN password, but allows
  changes. Restrict access via router/firewall rules if necessary.
* The configuration WLAN `BambuTagger-LabelBuddy` is WPA2-protected (password `987654321`, as with the BambuTagger gateway). After setup,
  it is only active in fallback mode.

---

## Acknowledgments / Sources

* Brother **Raster Command Reference QL-600/QL-710W/QL-720NW** (version 1.02) for status and raster protocol.
* [`pklaus/brother_ql`](https://github.com/pklaus/brother_ql) for the media/raster reference.
* BambuTagger/Bambuddy label printer driver (`brother_ql.py`, `brother_ql_media.py`) as reference for the
  QL-600 client sequence and the status block.
* [`gleb64/ct221b-linux-driver`](https://github.com/gleb64/ct221b-linux-driver) and
  [`DFC1990/flutter_label_printer_kit`](https://github.com/DFC1990/flutter_label_printer_kit) for TSPL bitmap,
  CT221B BLE service and status frames.
* M5Stack for the Atom Lite documentation and Espressif for the ESP32-S3 documentation.

## License

**GNU Affero General Public License v3.0 (AGPL-3.0)** – see [LICENSE](LICENSE).

The project is licensed under the AGPL-3.0 (GNU Affero General Public License, Version 3). Anyone who makes a modified version
accessible over a network must also make the source code of the running version available to the users of that version
(Section 13 of the AGPL). The source code of this project is located at
<https://github.com/VID-PRO/BambuTagger-LabelBuddy>; the web interface also links to the repository in the footer.
