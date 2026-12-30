// Bixolon SPP-R200II (ESC/POS) raster helpers. Pure C++ so the byte layout can
// be covered by host unit tests.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

namespace labelbuddy {

constexpr uint16_t kBixolonPrintDots = 384;   // 48 mm printable width at 203 dpi
constexpr uint16_t kBixolonPrintBytes = 48;   // 384 / 8
constexpr uint16_t kBixolonMaxBlockRows = 1600;

// GS v 0 raster bit-image header: 1D 76 30 m xL xH yL yH (m = 0, normal 203 dpi).
std::vector<uint8_t> buildEscPosRasterHeader(uint16_t xBytes, uint16_t rows);

// Converts one source row (1 = white, 0 = black, MSB first, as produced by the
// QL converter) into a 48-byte ESC/POS raster row (1 = black, 0 = white),
// centred horizontally in the 384-dot print area.
void buildEscPosRasterRow(const uint8_t* src, uint16_t srcWidthBytes,
                          uint8_t dst[kBixolonPrintBytes]);

// Command appended after the raster data: ESC J n (n dots, 0.125 mm units) in
// receipt mode (2) with the configured feed in mm, or CR in label mode (0/1) to
// feed to the next label.
std::vector<uint8_t> buildEscPosRasterFooter(uint8_t mediaMode, uint8_t feedMm);

// ESC @ (initialize printer, clears the print buffer and returns to the
// power-on default = receipt mode) followed by BS L L when label mode is
// requested. BS L L is only valid in receipt mode; sending BS L R in receipt
// mode would leave characters in the print buffer and corrupt GS v 0.
std::vector<uint8_t> buildBixolonInitCommand(uint8_t mediaMode);

// ESC @ + BS L L + BS L A: reset to receipt, enter label mode, auto-calibrate
// (feeds 3 labels).
std::vector<uint8_t> buildBixolonCalibrateCommand();

}  // namespace labelbuddy
