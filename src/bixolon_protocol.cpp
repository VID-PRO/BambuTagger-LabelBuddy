#include "bixolon_protocol.h"

#include <string.h>

namespace labelbuddy {

std::vector<uint8_t> buildEscPosRasterHeader(uint16_t xBytes, uint16_t rows) {
  std::vector<uint8_t> out(8);
  out[0] = 0x1D;  // GS
  out[1] = 0x76;  // v
  out[2] = 0x30;  // 0
  out[3] = 0x00;  // m = normal (203 dpi horizontal/vertical)
  out[4] = static_cast<uint8_t>(xBytes & 0xFF);
  out[5] = static_cast<uint8_t>((xBytes >> 8) & 0xFF);
  out[6] = static_cast<uint8_t>(rows & 0xFF);
  out[7] = static_cast<uint8_t>((rows >> 8) & 0xFF);
  return out;
}

void buildEscPosRasterRow(const uint8_t* src, uint16_t srcWidthBytes,
                          uint8_t dst[kBixolonPrintBytes]) {
  memset(dst, 0, kBixolonPrintBytes);
  if (!src || srcWidthBytes == 0) return;
  if (srcWidthBytes > kBixolonPrintBytes) srcWidthBytes = kBixolonPrintBytes;

  const int srcDots = static_cast<int>(srcWidthBytes) * 8;
  const int offsetDots = (static_cast<int>(kBixolonPrintDots) - srcDots) / 2;
  for (int x = 0; x < srcDots; ++x) {
    // QL bitmap uses 0 = black. ESC/POS raster uses 1 = black.
    const bool black = (src[x >> 3] & (0x80u >> (x & 7))) == 0;
    if (!black) continue;
    const int d = offsetDots + x;
    if (d < 0 || d >= kBixolonPrintDots) continue;
    dst[d >> 3] |= static_cast<uint8_t>(0x80u >> (d & 7));
  }
}

std::vector<uint8_t> buildEscPosRasterFooter(uint8_t mediaMode, uint8_t feedMm) {
  if (mediaMode == 2) {
    uint32_t dots = static_cast<uint32_t>(feedMm) * 8u;  // 203 dpi: 8 dots/mm (0.125 mm units)
    if (dots > 255u) dots = 255u;                        // ESC J n: n = 0..255
    return {0x1B, 0x4A, static_cast<uint8_t>(dots)};     // ESC J n: print and feed n dots
  }
  return {0x0D};  // CR: in label mode feeds to the next label position
}

std::vector<uint8_t> buildBixolonInitCommand(uint8_t mediaMode) {
  std::vector<uint8_t> out = {0x1B, 0x40};  // ESC @: clear buffer, default mode
  if (mediaMode != 2) {
    out.push_back(0x08);  // BS L L: select label mode (valid in receipt mode)
    out.push_back(0x4C);
    out.push_back(0x4C);
  }
  return out;
}

std::vector<uint8_t> buildBixolonCalibrateCommand() {
  // Reset to receipt, enter label mode, then auto calibration (feeds 3 labels).
  return {0x1B, 0x40, 0x08, 0x4C, 0x4C, 0x08, 0x4C, 0x41};
}

}  // namespace labelbuddy
