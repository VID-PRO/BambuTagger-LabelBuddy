#include "test_pattern.h"

#include <algorithm>
#include <string.h>

namespace {

struct Glyph {
  char ch;
  uint8_t rows[7];
};

const Glyph kGlyphs[] = {
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'6', {0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'0', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
};

const Glyph* findGlyph(char c) {
  for (const Glyph& g : kGlyphs) {
    if (g.ch == c) return &g;
  }
  return &kGlyphs[sizeof(kGlyphs) / sizeof(kGlyphs[0]) - 1];
}

class Canvas {
 public:
  Canvas(uint8_t widthBytes, uint16_t rows, std::vector<uint8_t>& buf)
      : w_(widthBytes * 8), h_(rows), bytes_(widthBytes), buf_(buf) {}

  void black(int x, int y) {
    if (x < 0 || y < 0 || x >= w_ || y >= h_) return;
    buf_[static_cast<size_t>(y) * bytes_ + (x >> 3)] &= static_cast<uint8_t>(~(0x80u >> (x & 7)));
  }

  void fillRect(int x, int y, int w, int h) {
    for (int yy = y; yy < y + h; ++yy)
      for (int xx = x; xx < x + w; ++xx) black(xx, yy);
  }

  void rect(int x, int y, int w, int h, int thickness) {
    fillRect(x, y, w, thickness);
    fillRect(x, y + h - thickness, w, thickness);
    fillRect(x, y, thickness, h);
    fillRect(x + w - thickness, y, thickness, h);
  }

  void line(int x0, int y0, int x1, int y1, int thickness = 1) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
      fillRect(x0 - thickness / 2, y0 - thickness / 2, thickness, thickness);
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }

  int textWidth(const char* text, int scale) const {
    const int n = static_cast<int>(strlen(text));
    return n > 0 ? n * 5 * scale + (n - 1) * scale : 0;
  }

  void text(const char* text, int centerX, int y, int scale) {
    int x = centerX - textWidth(text, scale) / 2;
    for (const char* p = text; *p; ++p) {
      const Glyph* g = findGlyph(*p);
      for (int row = 0; row < 7; ++row) {
        for (int col = 0; col < 5; ++col) {
          if (g->rows[row] & (1u << (4 - col))) {
            fillRect(x + col * scale, y + row * scale, scale, scale);
          }
        }
      }
      x += 6 * scale;
    }
  }

  int width() const { return w_; }
  int height() const { return h_; }

 private:
  int w_;
  int h_;
  uint8_t bytes_;
  std::vector<uint8_t>& buf_;
};

}  // namespace

void buildTestPattern(const labelbuddy::TargetConfig& target, std::vector<uint8_t>& bitmap) {
  const uint8_t wb = target.printWidthMm;
  const uint16_t rows = target.labelHeightMm * 8u;
  bitmap.assign(static_cast<size_t>(wb) * rows, 0xFF);
  Canvas c(wb, rows, bitmap);
  const int W = c.width();
  const int H = c.height();
  const int margin = std::max(3, std::min(W, H) / 32);
  const int border = std::max(2, std::min(W, H) / 100);

  c.rect(margin, margin, W - 2 * margin, H - 2 * margin, border);

  // Diagonal corner marks make mirrored or rotated output immediately obvious.
  const int mark = std::max(6, std::min(W, H) / 14);
  c.fillRect(margin + border + 2, margin + border + 2, mark, border);
  c.fillRect(margin + border + 2, margin + border + 2, border, mark);
  c.fillRect(W - margin - border - 2 - mark, margin + border + 2, mark, border);
  c.fillRect(W - margin - border - 2 - border, margin + border + 2, border, mark);

  const int titleScale = std::max(1, std::min(5, H / 56));
  const int subScale = std::max(1, std::min(3, H / 100));
  const int titleY = std::max(margin + border + mark + 2, H / 8);
  c.text("CT221B", W / 2, titleY, titleScale);

  int y = titleY + 7 * titleScale + std::max(2, H / 40);
  if (y + 7 * subScale + 4 < H - margin - border - 2) {
    c.text("QL-600", W / 2, y, subScale);
    y += 7 * subScale + std::max(3, H / 36);
  }

  // Bottom test bars: black/white reference bars and a small checker field.
  const int bottom = H - margin - border - 2;
  const int barsH = std::max(3, std::min(16, (bottom - y) / 3));
  const int barY = bottom - barsH;
  if (barY > y + 2) {
    const int x0 = margin + border + 3;
    const int x1 = W - margin - border - 3;
    const int regionW = x1 - x0;
    int x = x0;
    int bar = std::max(2, regionW / 40);
    int i = 0;
    while (x < x1) {
      int w = (i % 3 == 0) ? bar * 3 : (i % 3 == 1 ? bar * 2 : bar);
      if (i % 2 == 0) c.fillRect(x, barY, std::min(w, x1 - x), barsH);
      x += w;
      ++i;
    }
    // A diagonal across the free area between subtitle and bars checks that
    // the bitmap is neither mirrored nor upside down.
    if (barY - y > 8) {
      c.line(x0, y + 1, x1, barY - 2, 1);
      c.line(x0, barY - 2, x1, y + 1, 1);
    }
  }
}
