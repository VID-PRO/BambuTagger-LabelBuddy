#!/usr/bin/env python3
"""Send a Brother QL-600 raster job (like BambuTagger/Bambuddy) to BambuTagger-LabelBuddy.

The script performs the same TCP 9100 conversation as the Bambuddy QL driver:
invalidate + initialize + status request, check the 32-byte QL status reply,
send one compressed page and wait for the "printing completed" status.

No third-party packages are needed for the built-in test label. If Pillow is
installed, --image PATH can be used to print an arbitrary picture instead.

Examples:
    python tools/send_test_job.py --host 192.168.1.50 --tape 50 --length 30
    python tools/send_test_job.py --host bambutagger-labelbuddy.local --tape 62x29
    python tools/send_test_job.py --host 192.168.1.50 --image label.png
"""
from __future__ import annotations

import argparse
import socket
import struct
import sys
import time

HEAD_PINS = 720
BYTES_PER_LINE = 90
DPI = 300

TAPES = {
    "12": dict(width=12, length=0, dots=106, left=29, plen=0, feed=35, mtype=0x0A),
    "29": dict(width=29, length=0, dots=306, left=6, plen=0, feed=35, mtype=0x0A),
    "38": dict(width=38, length=0, dots=413, left=12, plen=0, feed=35, mtype=0x0A),
    "50": dict(width=50, length=0, dots=554, left=12, plen=0, feed=35, mtype=0x0A),
    "54": dict(width=54, length=0, dots=590, left=0, plen=0, feed=35, mtype=0x0A),
    "62": dict(width=62, length=0, dots=696, left=12, plen=0, feed=35, mtype=0x0A),
    "29x90": dict(width=29, length=90, dots=306, left=6, plen=991, feed=0, mtype=0x0B),
    "62x29": dict(width=62, length=29, dots=696, left=12, plen=271, feed=0, mtype=0x0B),
}

INVALIDATE = b"\x00" * 400
INITIALIZE = b"\x1b@"
STATUS_REQUEST = b"\x1biS"
JOB_PREAMBLE = INVALIDATE + INITIALIZE + b"\x1bia\x01"


def packbits(data: bytes) -> bytes:
    out = bytearray()
    literal = bytearray()

    def flush() -> None:
        for i in range(0, len(literal), 128):
            chunk = literal[i : i + 128]
            out.append(len(chunk) - 1)
            out.extend(chunk)
        literal.clear()

    i = 0
    n = len(data)
    while i < n:
        run = 1
        while i + run < n and run < 128 and data[i + run] == data[i]:
            run += 1
        if run >= 3 or (run == 2 and not literal):
            flush()
            out.append(257 - run)
            out.append(data[i])
        else:
            literal.extend(data[i : i + run])
        i += run
    flush()
    return bytes(out)


def builtin_pattern(width: int, height: int) -> list[bytearray]:
    """Rows of 0/1 (1 = black): border, diagonals, bars and a checker field."""
    rows = [bytearray(width) for _ in range(height)]
    margin = max(4, min(width, height) // 32)

    def rect(x: int, y: int, w: int, h: int) -> None:
        for yy in range(max(0, y), min(height, y + h)):
            row = rows[yy]
            for xx in range(max(0, x), min(width, x + w)):
                row[xx] = 1

    thick = max(2, min(width, height) // 90)
    rect(margin, margin, width - 2 * margin, thick)
    rect(margin, height - margin - thick, width - 2 * margin, thick)
    rect(margin, margin, thick, height - 2 * margin)
    rect(width - margin - thick, margin, thick, height - 2 * margin)

    # Corner registration blocks (top-left / bottom-right) to expose mirroring.
    mark = max(10, min(width, height) // 9)
    rect(margin + thick + 4, margin + thick + 4, mark, mark // 3)
    rect(margin + thick + 4, margin + thick + 4, mark // 3, mark)
    rect(width - margin - thick - 4 - mark, height - margin - thick - 4 - mark // 3, mark, mark // 3)
    rect(width - margin - thick - 4 - mark // 3, height - margin - thick - 4 - mark, mark // 3, mark)

    # Big diagonal cross through the middle.
    x0, x1 = margin + thick + 4, width - margin - thick - 4
    y0, y1 = margin + thick + 4, height - margin - thick - 4
    for x in range(x0, x1):
        t = (x - x0) / max(1, x1 - x0 - 1)
        ya = int(y0 + t * (y1 - y0))
        yb = int(y1 - t * (y1 - y0))
        for off in (-1, 0, 1):
            for y in (ya + off, yb + off):
                if 0 <= y < height:
                    rows[y][x] = 1

    # Checker field top-right, barcode-like bars bottom-left.
    cell = max(4, min(width, height) // 28)
    cx = width - margin - thick - 8 - (12 * cell)
    cy = margin + thick + 5
    for gy in range(6):
        for gx in range(12):
            if (gx + gy) % 2 == 0 and cx + gx * cell + cell <= width - margin - thick:
                rect(cx + gx * cell, cy + gy * cell, cell, cell)
    by = height - margin - thick - 9 - cell * 5
    bx = margin + thick + 8
    bar_widths = [2, 1, 3, 1, 1, 4, 1, 2, 1, 3, 2, 1, 1, 4, 2, 1, 3, 1]
    i = 0
    while by >= 0 and bx < width // 2 and i < 80:
        w = max(1, bar_widths[i % len(bar_widths)] * max(1, width // 300))
        if i % 2 == 0:
            rect(bx, by, w, cell * 5)
        bx += w + max(1, w // 2)
        i += 1
    return rows


def image_to_rows(path: str, width: int, height: int) -> list[bytearray]:
    try:
        from PIL import Image
    except ImportError as exc:  # pragma: no cover - user guidance
        raise SystemExit("Fuer --image wird Pillow benoetigt: pip install pillow") from exc
    img = Image.open(path).convert("L")
    img = img.resize((width, height))
    px = img.load()
    return [bytearray(1 if px[x, y] < 128 else 0 for x in range(width)) for y in range(height)]


def rasterize(rows: list[bytearray], tape: dict) -> list[bytes]:
    """Mirror and offset like Bambuddy's brother_ql.rasterize -> 90 bytes/row."""
    W = tape["dots"]
    left = tape["left"]
    lines: list[bytes] = []
    for row in rows:
        line = bytearray(BYTES_PER_LINE)
        for x in range(W):
            if row[x]:
                pin = left + W - 1 - x
                line[pin >> 3] |= 0x80 >> (pin & 7)
        lines.append(bytes(line))
    return lines


def build_page(lines: list[bytes], tape: dict) -> bytes:
    page = bytearray()
    page += b"\x1biz" + bytes([0xCE, tape["mtype"], tape["width"], tape["length"]])
    page += struct.pack("<L", len(lines)) + b"\x00\x00"
    page += b"\x1biM\x40"  # auto cut
    page += b"\x1biA\x01"  # cut each label
    page += b"\x1biK\x08"  # cut at end
    page += b"\x1bid" + struct.pack("<H", tape["feed"])
    page += b"M\x02"  # TIFF PackBits, as used for QL-600
    for line in lines:
        data = packbits(line)
        page += b"g\x00" + bytes([len(data)]) + data
    page += b"\x1a"
    return bytes(page)


def fmt_status(block: bytes) -> str:
    err1, err2 = block[8], block[9]
    width, mtype, length = block[10], block[11], block[17]
    stype, phase, batt = block[18], block[19], block[7]
    kind = {0x0A: "Endlosband", 0x0B: "gestanzt"}.get(mtype, f"unbekannt (0x{mtype:02X})")
    errors = []
    for bit, name in enumerate(["kein Medium", "Medienende", "Cutter-Stau", "", "Drucker belegt", "Drucker aus", "", "Luefterfehler"]):
        if err1 & (1 << bit) and name:
            errors.append(name)
    for bit, name in enumerate(["Medium wechseln", "Puffer voll", "Kommunikationsfehler", "", "Deckel offen", "", "Medienvorschub", "Systemfehler"]):
        if err2 & (1 << bit) and name:
            errors.append(name)
    return (
        f"Modell=0x{block[4]:02X} Medium={width}mm {kind} Laenge={length}mm "
        f"Statustyp=0x{stype:02X} Phase=0x{phase:02X} Fehler=[{', '.join(errors) if errors else 'keine'}]"
    )


def read_status(sock: socket.socket, buf: bytearray, timeout: float) -> tuple[bytes | None, bytearray]:
    deadline = time.monotonic() + timeout
    magic = b"\x80\x20\x42"
    while True:
        at = buf.find(magic)
        if at >= 0:
            del buf[:at]
            if len(buf) >= 32:
                block = bytes(buf[:32])
                if block[3] == 0x34:
                    del buf[:32]
                    return block, buf
                del buf[:1]
                continue
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            return None, buf
        sock.settimeout(remaining)
        try:
            chunk = sock.recv(4096)
        except socket.timeout:
            return None, buf
        except OSError:
            return None, buf
        if not chunk:
            return None, buf
        buf += chunk


def main() -> int:
    ap = argparse.ArgumentParser(description="Brother QL-600 Testauftrag an BambuTagger-LabelBuddy senden")
    ap.add_argument("--host", default="192.168.4.1", help="IP oder Hostname des Atom Lite (Standard 192.168.4.1)")
    ap.add_argument("--port", type=int, default=9100)
    ap.add_argument("--tape", choices=sorted(TAPES), default="50", help="Virtuelles Band (muss zur Web-Konfiguration passen)")
    ap.add_argument("--length", type=float, default=30.0, help="Etikettenlaenge in mm fuer Endlosbaender (Standard 30)")
    ap.add_argument("--image", help="Optional: Bilddatei statt Testmuster (benoetigt Pillow)")
    ap.add_argument("--timeout", type=float, default=30.0, help="Wartezeit auf Abschlussstatus in Sekunden")
    args = ap.parse_args()

    tape = TAPES[args.tape]
    width_dots = tape["dots"]
    if tape["plen"]:
        height = tape["plen"]
    else:
        height = max(1, round(args.length * DPI / 25.4))

    if args.image:
        rows = image_to_rows(args.image, width_dots, height)
    else:
        rows = builtin_pattern(width_dots, height)

    lines = rasterize(rows, tape)
    page = build_page(lines, tape)
    print(f"Band {args.tape}: {tape['width']} mm, {len(lines)} Zeilen, Seite {len(page)} Bytes (PackBits)")

    with socket.create_connection((args.host, args.port), timeout=5.0) as sock:
        sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        buf = bytearray()
        sock.sendall(INVALIDATE + INITIALIZE + STATUS_REQUEST)
        block, buf = read_status(sock, buf, 2.0)
        if block is None:
            print("Warnung: keine Statusantwort innerhalb von 2 s (Proxy antwortet trotzdem auf Druckdaten)")
        else:
            print("Status vor Druck:", fmt_status(block))
            if block[8] or block[9]:
                print("Der Proxy meldet einen Fehler - Auftrag wird nicht gesendet.")
                return 2
            if block[10] != tape["width"] or block[11] != tape["mtype"] or block[17] != tape["length"]:
                print(
                    f"Band passt nicht: Proxy meldet {block[10]} mm Typ 0x{block[11]:02X} Laenge {block[17]} mm, "
                    f"angefragt {tape['width']} mm Typ 0x{tape['mtype']:02X} Laenge {tape['length']} mm."
                )
                print("Bitte --tape passend zur Weboberflaeche waehlen.")
                return 3

        sock.sendall(JOB_PREAMBLE + page)
        print("Seite gesendet, warte auf Abschlussstatus ...")
        deadline = time.monotonic() + args.timeout
        while time.monotonic() < deadline:
            block, buf = read_status(sock, buf, max(0.1, deadline - time.monotonic()))
            if block is None:
                break
            print("Status:", fmt_status(block))
            if block[8] or block[9] or block[18] == 0x02:
                print("Druck fehlgeschlagen.")
                return 4
            if block[18] == 0x01:
                print("Druck abgeschlossen.")
                return 0
        print("Kein Abschlussstatus erhalten (Zeitlimit).")
        return 5


if __name__ == "__main__":
    sys.exit(main())
