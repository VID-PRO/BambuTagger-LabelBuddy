# Protokollnotizen

Diese Notizen dokumentieren, was `BambuTagger-LabelBuddy` auf beiden Seiten erwartet. Sie sind aus der
Brother-Raster-Referenz, dem Bambuddy-QL-Treiber und den öffentlichen CT221B-Referenzen abgeleitet.

## 1. Brother QL-600 über TCP 9100

### Ablauf eines Auftrags (BambuTagger/Bambuddy)

1. Verbindung auf Port 9100.
2. `00` × 400 (Invalidate) + `1B 40` (Initialize) + `1B 69 53` (Status Request).
3. Antwort: 32-Byte-Statusblock. Der Client prüft Fehler und Medium (Breite, Typ, Länge).
4. `00` × 400 + `1B 40` + `1B 69 61 01` (Rastermodus).
5. Pro Seite:
   * `1B 69 7A` + 10 Byte Print Information (Medium, Rasterzeilen `n5..n8` little-endian)
   * `1B 69 4D n` Auto Cut, `1B 69 41 n` Cut Every, `1B 69 4B n` Expanded Mode
   * `1B 69 64 n1 n2` Feed-Margin (Little Endian)
   * `4D 02` (TIFF/PackBits) oder `4D 00` (unkomprimiert)
   * Rasterzeilen: `67 00 n <n Bytes>` oder `5A` (leere Zeile, nur bei Komprimierung)
   * `1A` (letzte Seite) bzw. `0C` (weitere Seite)
6. Nach jeder Seite sendet der Drucker Status `01` (Printing completed).

### Statusblock (32 Byte)

| Offset | Inhalt | Wert in dieser Firmware |
| --- | --- | --- |
| 0..2 | Kennung | `80 20 42` |
| 3 | Seriencode | `34` |
| 4 | Modellcode | `47` (`G` = QL-600) |
| 5..7 | reserviert | `30 00 00` (wie ein realer QL-600) |
| 8 | Fehler 1 | Bit 0 kein Medium, Bit 1 Medienende, Bit 5 Drucker aus |
| 9 | Fehler 2 | Bit 0 Medium wechseln, Bit 2 Kommunikation, Bit 4 Deckel offen, Bit 6 Vorschub, Bit 7 System |
| 10 | Medienbreite (mm) | aus dem virtuellen Band |
| 11 | Medientyp | `0A` Endlosband, `0B` gestanzt |
| 12..13 | reserviert | `00 00` |
| 14 | reserviert | `03` (Beobachtung am QL-600) |
| 15 | Modus | `00` |
| 16 | reserviert | `00` |
| 17 | Medienlänge (mm) | `00` bei Endlosband |
| 18 | Statustyp | `00` Antwort, `01` abgeschlossen, `02` Fehler |
| 19 | Phasentyp | `00` |
| 20..21 | Phasennummer | `00 00` |
| 22 | Notification | `00` |
| 23..31 | reserviert | `00` |

Vergleich: Ein am QL-600 mit DK-11209 (62 × 29 mm) aufgenommener Statusblock lautet
`80 20 42 34 47 30 00 00 00 00 3E 0B 00 00 03 00 00 1D 00` + 14 × `00`.

### Rasterzeile

* 720 Pins = 90 Byte, MSB zuerst.
* Das Bild ist gespiegelt und steht ab `left_margin_pins` im 720-Pin-Raster.
* Bandtabelle:

| ID | Breite × Länge | Druckbare Punkte | Linker Rand (Pins) | Druckbare Länge | Feed-Margin | Medientyp |
| --- | --- | --- | --- | --- | --- | --- |
| `12` | 12 mm | 106 | 29 | – | 35 | `0A` |
| `29` | 29 mm | 306 | 6 | – | 35 | `0A` |
| `38` | 38 mm | 413 | 12 | – | 35 | `0A` |
| `50` | 50 mm | 554 | 12 | – | 35 | `0A` |
| `54` | 54 mm | 590 | 0 | – | 35 | `0A` |
| `62` | 62 mm | 696 | 12 | – | 35 | `0A` |
| `29x90` | 29 × 90 mm | 306 | 6 | 991 | 0 | `0B` |
| `62x29` | 62 × 29 mm | 696 | 12 | 271 | 0 | `0B` |

### PackBits (M 02)

TIFF-PackBits, 90 Byte pro Zeile nach dem Dekodieren. Steuerbyte `0..127`: `n+1` Literalbytes folgen;
`129..255` (als `-127..-1` interpretiert): das nächste Byte wird `1-n` mal wiederholt; `128` ist ein No-op.
`Z` fügt eine leere Zeile (90 × `00`) ein. `g` ohne Komprimierung liefert 90 Byte direkt.

## 2. CT221B über BLE

### GATT

| Rolle | UUID |
| --- | --- |
| Service | `49535343-fe7d-4ae5-8fa9-9fafd205e455` |
| Write | `49535343-8841-43f4-a8d4-ecbe34729bb3` (Fallback `49535343-aca3-481c-91ec-d85e28a60318`) |
| Notify | `49535343-1e4d-4bd9-ba61-23c647249616` |
| Notify-Fallback | `49535343-aca3-481c-91ec-d85e28a60318`, dann Write-Charakteristik |

Der Atom Lite scannt aktiv nach Geräten, deren Name den Filter (Standard `CT221B`) enthält oder die den
Service bewerben. Die Adresse des zuerst gefundenen Geräts wird gespeichert.

### Clabel-Framing (DD-Frames)

* Handshake: `DD 00 05 04 00 00 E5 DD` (nach dem Verbinden, ca. 250 ms danach).
* Statusabfrage: `DD 00 05 03 00 00 E5 DD` (nach Handshake und danach alle 15 s im Leerlauf).
* Passive Antwort: `DD 00 01 81 00 01 <Status> <Prüfsumme> DD`.
* Aktive Antwort: `DD 00 05 83 00 01 <Status> <Akku> DD`.
* Akku-Notification: `DD 00 05 86 00 01 <Akku> <Prüfsumme> DD`.

Bekannte Statuswerte: `20` bereit, `04` kein Papier, `05` Deckel offen, `01` Fehler. Andere Werte (z. B. `E5`)
werden gespeichert, aber nicht als Fehler gewertet. Die Bluetooth-Daten enthalten dieselben TSPL-Befehle
wie die USB-Verbindung; die DD-Frames werden vom Drucker-Parser akzeptiert und sind vom Clabel-App-Pfad belegt.

### TSPL-Bitmap

```text
BITMAP 0,0,<Breite in Byte>,<Höhe in Zeilen>,1,<Daten>
```

* `<Breite in Byte>` = Millimeter Druckbreite (1 Byte = 8 Punkte = 1 mm), max. 48.
* `<Höhe in Zeilen>` = Etikettenhöhe in mm × 8.
* Daten: zeilenweise, MSB zuerst; `0` = schwarz, `1` = weiß; Länge = Breite × Höhe Byte.
* Setup davor (optional, Standard an): `SIZE`, `GAP`/`BLINE`, `DIRECTION 0,0`, `REFERENCE 0,0`, `DENSITY`,
  `OFFSET 0 mm`, `SPEED`, `CLS`; danach `\r\nPRINT 1,1\r\n`.

## 3. Umwandlung

1. QL-Zeile (90 Byte) nehmen, Bereich `[left_margin_pins, left_margin_pins + printable_dots)` ausschneiden,
   Spaltenreihenfolge umkehren → aufrechtes Quellbild (Breite `printable_dots`, Höhe `rasterLines`).
2. Optional drehen (`orientation`):
   * `0` Automatisch: 90° im Uhrzeigersinn, wenn `rasterLines >= printable_dots` (BambuTagger/Bambuddy-Regel für
     Etiketten, die längs zum Band laufen und deshalb um 90° nach links gedreht gesendet werden).
   * `1` 0° (QL-Raster unverändert), `2` 90° im Uhrzeigersinn, `3` 90° gegen den Uhrzeigersinn.
   * Bei 90° werden physische Breite und Höhe getauscht.
3. Physische Zielgröße in CT221B-Punkten (8 Punkte/mm):
   * ohne Drehung: Breite `printable_dots × 8 / (300 / 25,4)`, Höhe `rasterLines × 8 / (dpiY / 25,4)`
   * mit Drehung: Breite `rasterLines × 8 / (dpiY / 25,4)`, Höhe `printable_dots × 8 / (300 / 25,4)`
   * `dpiY = 300` oder `600` bei Hochauflösung
4. Nutzbare Fläche: `availW = outWidth - 2 × marginDots`, `availH = outHeight - 2 × marginDots`
   (`marginDots = marginMm × 8`).
   * `fitMode = 0` (Proportional): `scale = min(1, availW / Breite, availH / Höhe)` → nie vergrößern.
   * `fitMode = 1` (Etikett füllen): Inhalt wird unabhängig in X und Y auf `availW × availH` gestreckt.
5. Inhalt in der Zielbitmap zentrieren, Flächenmittelung (Schwellwert 0,38) in beiden Richtungen.
6. Zielbitmap mit `0xFF` initialisieren, schwarze Punkte auf `0` löschen.

### Streaming bei 90°-Drehung

Ohne Drehung entsprechen die eintreffenden QL-Zeilen den Zielzeilen; bei 90° entsprechen sie den Zielspalten.
Der Konverter verwendet daher dieselbe Strom-/Carry-Akkumulierung, nur mit vertauschten Achsen:

* 90° im Uhrzeigersinn: Quellzeile 0 landet in der rechtesten Zielspalte, Quellspalte `x` in Zielzeile `x`.
* 90° gegen den Uhrzeigersinn: Quellzeile 0 landet in der linkesten Zielspalte, Quellspalte `x` in Zielzeile `W-1-x`.

Damit bleibt der Speicherbedarf unabhängig von der QL-Seitenlänge.
