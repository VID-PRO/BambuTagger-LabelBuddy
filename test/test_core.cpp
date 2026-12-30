// Host unit tests for the protocol/conversion core.
//
// Build & run from the project root:
//   Linux/macOS:
//     g++ -std=c++17 -Wall -Wextra -Werror -Isrc test/test_core.cpp src/ql_protocol.cpp -o test_core && ./test_core
//   Windows (Visual Studio Build Tools, from a Developer Command Prompt):
//     cl /nologo /std:c++17 /EHsc /W3 /I src test\test_core.cpp src\ql_protocol.cpp /Fe:test_core.exe
//     test_core.exe
//
// See README.md ("Selbst testen / entwickeln").

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <functional>
#include <string>
#include <vector>

#include "bixolon_protocol.h"
#include "ql_protocol.h"

using namespace labelbuddy;

static int gChecks = 0;
static int gFails = 0;

#define CHECK(cond)                                                          \
  do {                                                                       \
    ++gChecks;                                                               \
    if (!(cond)) {                                                           \
      ++gFails;                                                              \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
    }                                                                        \
  } while (0)

#define CHECK_EQ_INT(a, b)                                                   \
  do {                                                                       \
    ++gChecks;                                                               \
    long long _va = static_cast<long long>(a);                               \
    long long _vb = static_cast<long long>(b);                               \
    if (_va != _vb) {                                                        \
      ++gFails;                                                              \
      fprintf(stderr, "FAIL %s:%d: %s (%lld) != %s (%lld)\n", __FILE__,      \
              __LINE__, #a, _va, #b, _vb);                                   \
    }                                                                        \
  } while (0)

namespace {

// --- helpers ---------------------------------------------------------------

std::vector<uint8_t> packBits(const std::vector<uint8_t>& data) {
  std::vector<uint8_t> out;
  std::vector<uint8_t> literal;
  auto flush = [&]() {
    for (size_t i = 0; i < literal.size(); i += 128) {
      size_t n = std::min<size_t>(128, literal.size() - i);
      out.push_back(static_cast<uint8_t>(n - 1));
      out.insert(out.end(), literal.begin() + i, literal.begin() + i + n);
    }
    literal.clear();
  };
  size_t i = 0;
  while (i < data.size()) {
    size_t run = 1;
    while (i + run < data.size() && run < 128 && data[i + run] == data[i]) ++run;
    if (run >= 3 || (run == 2 && literal.empty())) {
      flush();
      out.push_back(static_cast<uint8_t>(257 - run));
      out.push_back(data[i]);
    } else {
      literal.insert(literal.end(), data.begin() + i, data.begin() + i + run);
    }
    i += run;
  }
  flush();
  return out;
}

// Build one Brother raster line from an upright source bitmap.
using PixelFn = std::function<bool(uint16_t x, uint16_t y)>;

std::vector<uint8_t> makeQlLine(const TapeSpec& tape, uint32_t y, const PixelFn& fn) {
  std::vector<uint8_t> line(90, 0);
  for (uint16_t x = 0; x < tape.printableDots; ++x) {
    if (!fn(x, y)) continue;
    uint16_t pin = static_cast<uint16_t>(tape.leftMarginPins + tape.printableDots - 1 - x);
    line[pin >> 3] |= static_cast<uint8_t>(0x80u >> (pin & 7));
  }
  return line;
}

// Append a complete QL page, formatted like BambuTagger/Bambuddy's QL-600 job.
void appendPage(std::vector<uint8_t>& job, const TapeSpec& tape, uint32_t rows, const PixelFn& fn,
                bool compress, bool useZeroLines, bool finalPage) {
  const uint8_t flags = 0xCE;
  job.push_back(0x1B); job.push_back('i'); job.push_back('z');
  job.push_back(flags);
  job.push_back(tape.mediaType);
  job.push_back(tape.widthMm);
  job.push_back(tape.lengthMm);
  job.push_back(static_cast<uint8_t>(rows & 0xFF));
  job.push_back(static_cast<uint8_t>((rows >> 8) & 0xFF));
  job.push_back(static_cast<uint8_t>((rows >> 16) & 0xFF));
  job.push_back(static_cast<uint8_t>((rows >> 24) & 0xFF));
  job.push_back(0x00);
  job.push_back(0x00);
  // auto cut, cut every, cut at end
  job.push_back(0x1B); job.push_back('i'); job.push_back('M'); job.push_back(0x40);
  job.push_back(0x1B); job.push_back('i'); job.push_back('A'); job.push_back(0x01);
  job.push_back(0x1B); job.push_back('i'); job.push_back('K'); job.push_back(0x08);
  // feed margin
  uint16_t margin = tape.feedMarginDots;
  job.push_back(0x1B); job.push_back('i'); job.push_back('d');
  job.push_back(static_cast<uint8_t>(margin & 0xFF));
  job.push_back(static_cast<uint8_t>(margin >> 8));
  // compression
  job.push_back('M');
  job.push_back(compress ? 0x02 : 0x00);
  for (uint32_t y = 0; y < rows; ++y) {
    auto line = makeQlLine(tape, y, fn);
    bool blank = true;
    for (uint8_t v : line) if (v) { blank = false; break; }
    if (useZeroLines && compress && blank) {
      job.push_back('Z');
      continue;
    }
    std::vector<uint8_t> payload = compress ? packBits(line) : line;
    job.push_back('g');
    job.push_back(0x00);
    job.push_back(static_cast<uint8_t>(payload.size()));
    job.insert(job.end(), payload.begin(), payload.end());
  }
  job.push_back(finalPage ? 0x1A : 0x0C);
}

void appendPreamble(std::vector<uint8_t>& job, bool withStatusRequest) {
  job.insert(job.end(), 400, 0x00);
  job.push_back(0x1B); job.push_back('@');
  if (withStatusRequest) {
    job.push_back(0x1B); job.push_back('i'); job.push_back('S');
    return;
  }
  job.push_back(0x1B); job.push_back('i'); job.push_back('a'); job.push_back(0x01);
}

bool isBlack(const std::vector<uint8_t>& bmp, uint16_t widthBytes, uint16_t x, uint16_t y) {
  size_t idx = static_cast<size_t>(y) * widthBytes + (x >> 3);
  return (bmp[idx] & (0x80u >> (x & 7))) == 0;
}

bool rowAllBlack(const std::vector<uint8_t>& bmp, uint16_t widthBytes, uint16_t y, uint16_t x0, uint16_t x1) {
  for (uint16_t x = x0; x < x1; ++x) {
    if (!isBlack(bmp, widthBytes, x, y)) return false;
  }
  return true;
}

bool rowAllWhite(const std::vector<uint8_t>& bmp, uint16_t widthBytes, uint16_t y, uint16_t x0, uint16_t x1) {
  for (uint16_t x = x0; x < x1; ++x) {
    if (isBlack(bmp, widthBytes, x, y)) return false;
  }
  return true;
}

// Mock printer pipeline: parser -> converter -> collected TSPL jobs.
struct Pipeline : public QLHandler {
  const TapeSpec& tape;
  TargetConfig target;
  QLPageConverter converter;
  int statusRequests = 0;
  int initCount = 0;
  int beginCount = 0;
  int endCount = 0;
  int lastMode = -1;
  QLPageHeader lastHeader;
  uint32_t lineCount = 0;
  uint32_t zeroCount = 0;
  bool lastPageFinal = false;
  std::vector<ConvertStats> stats;
  std::vector<TargetConfig> configs;
  std::vector<std::vector<uint8_t>> tspLbits;

  Pipeline(const TapeSpec& t, TargetConfig cfg) : tape(t), target(cfg) {
    converter.setTarget(cfg);
  }

  void onInitialize() override { ++initCount; }
  void onMode(uint8_t mode) override { lastMode = mode; }
  void onStatusRequest() override { ++statusRequests; }
  void onPageBegin(const QLPageHeader& h) override {
    ++beginCount;
    lastHeader = h;
    std::string err;
    bool ok = converter.beginPage(tape, h.rasterLines, h.highRes, &err);
    CHECK(ok);
  }
  void onRasterLine(const uint8_t line[90]) override {
    ++lineCount;
    converter.addLine(line);
  }
  void onZeroLine() override {
    ++zeroCount;
    ++lineCount;
    converter.addZeroLine();
  }
  void onPageEnd(bool finalPage) override {
    ++endCount;
    lastPageFinal = finalPage;
    ConvertStats s = converter.finishPage();
    stats.push_back(s);
    CHECK(s.ok);
    if (!s.ok) return;
    configs.push_back(converter.target());
    std::string hdr = buildTsplHeader(converter.target(), converter.widthBytes(), converter.rows());
    std::vector<uint8_t> b(hdr.begin(), hdr.end());
    b.insert(b.end(), converter.bitmap().begin(), converter.bitmap().end());
    std::string ftr = buildTsplFooter();
    b.insert(b.end(), ftr.begin(), ftr.end());
    tspLbits.push_back(std::move(b));
  }
};

// ---------------------------------------------------------------------------
// tests
// ---------------------------------------------------------------------------

void testTapeSpecsAndStatus() {
  size_t n = 0;
  const TapeSpec* tapes = tapeSpecs(n);
  CHECK_EQ_INT(n, 8);
  CHECK(tapes != nullptr);
  CHECK(findTapeSpec("50") != nullptr);
  CHECK(findTapeSpec("62x29") != nullptr);
  CHECK(findTapeSpec("nope") == nullptr);

  const TapeSpec* t50 = findTapeSpec("50");
  CHECK_EQ_INT(t50->printableDots, 554);
  CHECK_EQ_INT(t50->leftMarginPins, 12);
  CHECK_EQ_INT(t50->mediaType, 0x0A);
  CHECK_EQ_INT(t50->widthMm, 50);
  CHECK_EQ_INT(t50->feedMarginDots, 35);

  const TapeSpec* t62x29 = findTapeSpec("62x29");
  CHECK_EQ_INT(t62x29->printableDots, 696);
  CHECK_EQ_INT(t62x29->printableLengthDots, 271);
  CHECK_EQ_INT(t62x29->mediaType, 0x0B);

  // 62 x 29 mm status block, compared with a capture from a real QL-600 with
  // DK-11209 media (see Bambuddy test_brother_ql_3612.py).
  uint8_t status[32] = {0};
  buildQlStatus(status, *t62x29);
  const uint8_t expected[32] = {
      0x80, 0x20, 0x42, 0x34, 0x47, 0x30, 0x00, 0x00, 0x00, 0x00, 0x3E, 0x0B, 0x00, 0x00, 0x03, 0x00,
      0x00, 0x1D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
  CHECK_EQ_INT(sizeof(expected), 32);
  CHECK(memcmp(status, expected, 32) == 0);

  uint8_t status50[32] = {0};
  buildQlStatus(status50, *t50, kQlStatusCompleted);
  CHECK_EQ_INT(status50[10], 50);
  CHECK_EQ_INT(status50[11], 0x0A);
  CHECK_EQ_INT(status50[17], 0);
  CHECK_EQ_INT(status50[18], 1);
}

void testPackBits() {
  // Example from Brother's Raster Command Reference (M 02 / TIFF PackBits).
  const uint8_t packed[] = {0xED, 0x00, 0xFF, 0x22, 0x05, 0x23, 0xBA, 0xBF, 0xA2, 0x22, 0x2B};
  uint8_t out[90];
  size_t n = decodePackBits(packed, sizeof(packed), out, sizeof(out));
  CHECK_EQ_INT(n, 28);
  for (int i = 0; i < 20; ++i) CHECK_EQ_INT(out[i], 0x00);
  CHECK_EQ_INT(out[20], 0x22);
  CHECK_EQ_INT(out[21], 0x22);
  const uint8_t tail[] = {0x23, 0xBA, 0xBF, 0xA2, 0x22, 0x2B};
  for (int i = 0; i < 6; ++i) CHECK_EQ_INT(out[22 + i], tail[i]);
  for (int i = 28; i < 90; ++i) CHECK_EQ_INT(out[i], 0x00);

  // Round-trip every kind of row through our packer and Brother's decoder.
  uint8_t row[90];
  for (int variant = 0; variant < 6; ++variant) {
    for (int i = 0; i < 90; ++i) {
      switch (variant) {
        case 0: row[i] = 0; break;
        case 1: row[i] = 0xFF; break;
        case 2: row[i] = static_cast<uint8_t>(i); break;
        case 3: row[i] = static_cast<uint8_t>((i / 3) & 1 ? 0xAA : 0x00); break;
        case 4: row[i] = static_cast<uint8_t>((i % 5 == 0) ? 0x7F : 0x00); break;
        default: row[i] = static_cast<uint8_t>((i * 37 + variant) & 0xFF); break;
      }
    }
    std::vector<uint8_t> v(row, row + 90);
    auto p = packBits(v);
    CHECK(p.size() <= 91);
    uint8_t dec[90];
    size_t dn = decodePackBits(p.data(), p.size(), dec, sizeof(dec));
    CHECK_EQ_INT(dn, 90);
    CHECK(memcmp(row, dec, 90) == 0);
  }
}

void testStreamParserAndCompressedJob() {
  const TapeSpec* tape = findTapeSpec("50");
  TargetConfig cfg;
  cfg.rollWidthMm = 50; cfg.printWidthMm = 48; cfg.labelHeightMm = 30; cfg.marginMm = 0;
  Pipeline pipe(*tape, cfg);

  // Top-left block + bottom bar to verify orientation later.
  const uint32_t rows = 354;
  PixelFn fn = [](uint16_t x, uint16_t y) {
    if (x < 60 && y < 40) return true;         // top-left block
    if (y >= 314 && x < 100) return true;      // bottom-left block
    return false;
  };

  std::vector<uint8_t> job;
  appendPreamble(job, true);   // invalidate + init + status request
  uint8_t status[32];
  buildQlStatus(status, *tape);
  appendPreamble(job, false);  // invalidate + init + raster mode
  appendPage(job, *tape, rows, fn, true, true, true);
  job.push_back(0x1B); job.push_back('i'); job.push_back('a'); job.push_back(0xFF);

  QLStreamParser parser(pipe);
  // Feed with awkward chunk sizes to exercise split commands and payloads.
  size_t off = 0;
  const size_t chunks[] = {1, 2, 3, 5, 7, 11, 13, 17, 1, 4, 64, 9};
  size_t ci = 0;
  while (off < job.size()) {
    size_t n = std::min(chunks[ci++ % 12], job.size() - off);
    parser.feed(job.data() + off, n);
    off += n;
  }
  CHECK_EQ_INT(pipe.statusRequests, 1);
  CHECK_EQ_INT(pipe.initCount, 2);
  CHECK_EQ_INT(pipe.beginCount, 1);
  CHECK_EQ_INT(pipe.endCount, 1);
  CHECK_EQ_INT(pipe.lastMode, 0xFF);
  CHECK_EQ_INT(pipe.lastHeader.rasterLines, rows);
  CHECK_EQ_INT(pipe.lastHeader.compression, 2);
  CHECK(pipe.lastHeader.highRes == false);
  CHECK(pipe.lastHeader.autoCut == true);
  CHECK(pipe.lastHeader.cutAtEnd == true);
  CHECK_EQ_INT(pipe.lastHeader.marginDots, 35);
  CHECK_EQ_INT(pipe.lineCount, rows);
  CHECK(pipe.zeroCount > 0);
  CHECK(pipe.lastPageFinal == true);
  CHECK_EQ_INT(pipe.stats.size(), 1);

  const ConvertStats& s = pipe.stats[0];
  CHECK(s.ok);
  CHECK_EQ_INT(s.declaredRows, 354);
  CHECK_EQ_INT(s.receivedRows, 354);
  CHECK_EQ_INT(s.contentWidth, 375);
  CHECK_EQ_INT(s.contentHeight, 240);
  CHECK_EQ_INT(s.offsetX, 4);
  CHECK_EQ_INT(s.offsetY, 0);
  CHECK(fabsf(s.scale - 1.0f) < 0.001f);

  // Re-run conversion directly to inspect pixels.
  QLPageConverter conv;
  conv.setTarget(cfg);
  std::string err;
  CHECK(conv.beginPage(*tape, rows, false, &err));
  for (uint32_t y = 0; y < rows; ++y) {
    auto line = makeQlLine(*tape, y, fn);
    conv.addLine(line.data());
  }
  ConvertStats cs = conv.finishPage();
  CHECK(cs.ok);
  const auto& bmp = conv.bitmap();
  CHECK_EQ_INT(bmp.size(), 48u * 240u);
  const uint16_t wb = conv.widthBytes();
  // Top-left block: present at left, absent at right.
  CHECK(isBlack(bmp, wb, 4, 0));
  CHECK(isBlack(bmp, wb, 30, 15));
  CHECK(!isBlack(bmp, wb, 4 + 50, 5));      // 60 source dots -> ~40.6 output dots
  CHECK(!isBlack(bmp, wb, 200, 10));
  // Bottom-left block: present near the bottom, absent on the right.
  CHECK(isBlack(bmp, wb, 4, 235));
  CHECK(isBlack(bmp, wb, 50, 235));
  CHECK(!isBlack(bmp, wb, 200, 235));
  // Middle is blank.
  CHECK(!isBlack(bmp, wb, 4, 120));
  CHECK(!isBlack(bmp, wb, 380, 120));
}

void testTwoPagesUncompressedIntermediate() {
  const TapeSpec* tape = findTapeSpec("62x29");
  TargetConfig cfg;
  cfg.printWidthMm = 48; cfg.labelHeightMm = 30; cfg.marginMm = 0;
  Pipeline pipe(*tape, cfg);
  PixelFn blank = [](uint16_t, uint16_t) { return false; };

  std::vector<uint8_t> job;
  appendPreamble(job, true);
  appendPage(job, *tape, 271, blank, false, false, false);  // ends with FF (0x0C)
  appendPage(job, *tape, 271, blank, false, false, true);   // ends with SUB (0x1A)

  QLStreamParser parser(pipe);
  parser.feed(job.data(), job.size());
  CHECK_EQ_INT(pipe.statusRequests, 1);
  CHECK_EQ_INT(pipe.beginCount, 2);
  CHECK_EQ_INT(pipe.endCount, 2);
  CHECK_EQ_INT(pipe.lineCount, 542);
  CHECK(pipe.lastHeader.compression == 0);
  CHECK(pipe.lastPageFinal == true);
  CHECK_EQ_INT(pipe.stats.size(), 2);
  if (pipe.stats.size() == 2) {
    CHECK_EQ_INT(pipe.stats[0].declaredRows, 271);
    CHECK_EQ_INT(pipe.stats[0].contentWidth, 384);
    CHECK_EQ_INT(pipe.stats[0].contentHeight, 150);
    CHECK_EQ_INT(pipe.stats[0].offsetX, 0);
    CHECK_EQ_INT(pipe.stats[0].offsetY, 45);
  }
}

void testFullBlackGeometryForTapes() {
  struct Case {
    const char* tape;
    uint32_t rows;
    uint8_t printWidth;
    uint16_t labelHeight;
    uint16_t expW;
    uint16_t expH;
    uint16_t expX;
    uint16_t expY;
  };
  // All black source pages: the resulting bitmap must be black exactly inside
  // the expected centred rectangle.
  const Case cases[] = {
      {"62x29", 271, 48, 30, 384, 150, 0, 45},
      {"12", 142, 48, 30, 72, 96, 156, 72},
      {"62", 354, 48, 30, 384, 195, 0, 22},
      {"29x90", 991, 48, 30, 74, 240, 155, 0},
      {"50", 1063, 48, 30, 125, 240, 129, 0},
      {"50", 354, 40, 30, 320, 204, 0, 18},
  };

  for (const Case& c : cases) {
    const TapeSpec* tape = findTapeSpec(c.tape);
    CHECK(tape != nullptr);
    if (!tape) continue;
    TargetConfig cfg;
    cfg.rollWidthMm = 50;
    cfg.printWidthMm = c.printWidth;
    cfg.labelHeightMm = c.labelHeight;
    cfg.orientation = ORIENT_0;  // geometry cases below are without rotation or margins
    cfg.marginMm = 0;
    QLPageConverter conv;
    conv.setTarget(cfg);
    std::string err;
    CHECK(conv.beginPage(*tape, c.rows, false, &err));
    const uint8_t full[90] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
                              0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
                              0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
                              0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
                              0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
                              0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
    // Mark every pin in the printable region as black, even for tapes whose
    // unused pins would otherwise stay zero. A full-0xFF line is black
    // everywhere including the margins; margins must not be printed, so build
    // a line with only the printable area set.
    uint8_t region[90] = {0};
    for (uint16_t x = 0; x < tape->printableDots; ++x) {
      uint16_t pin = static_cast<uint16_t>(tape->leftMarginPins + tape->printableDots - 1 - x);
      region[pin >> 3] |= static_cast<uint8_t>(0x80u >> (pin & 7));
    }
    (void)full;
    for (uint32_t y = 0; y < c.rows; ++y) conv.addLine(region);
    ConvertStats s = conv.finishPage();
    CHECK(s.ok);
    CHECK_EQ_INT(s.contentWidth, c.expW);
    CHECK_EQ_INT(s.contentHeight, c.expH);
    CHECK_EQ_INT(s.offsetX, c.expX);
    CHECK_EQ_INT(s.offsetY, c.expY);
    const auto& bmp = conv.bitmap();
    const uint16_t wb = conv.widthBytes();
    CHECK_EQ_INT(conv.rows(), static_cast<uint16_t>(c.labelHeight) * 8);
    // Row just above content: white everywhere.
    if (c.expY > 0) {
      CHECK(rowAllWhite(bmp, wb, c.expY - 1, 0, c.expW));
    }
    // First and last content rows: black exactly inside [expX, expX+expW).
    CHECK(rowAllBlack(bmp, wb, c.expY, c.expX, c.expX + c.expW));
    CHECK(rowAllBlack(bmp, wb, c.expY + c.expH - 1, c.expX, c.expX + c.expW));
    if (c.expX > 0) {
      CHECK(!isBlack(bmp, wb, c.expX - 1, c.expY + c.expH / 2));
    }
    if (c.expX + c.expW < static_cast<uint16_t>(c.printWidth) * 8) {
      CHECK(!isBlack(bmp, wb, c.expX + c.expW, c.expY + c.expH / 2));
    }
    if (c.expY + c.expH < static_cast<uint16_t>(c.labelHeight) * 8) {
      CHECK(rowAllWhite(bmp, wb, c.expY + c.expH, 0, c.expW));
    }
  }
}

void testOrientationModes() {
  struct GeoCase {
    const char* tape;
    uint32_t rows;
    uint8_t printW;
    uint16_t labelH;
    uint8_t orientation;
    uint8_t fitMode;
    uint8_t marginMm;
    uint16_t expW, expH, expX, expY;
  };
  const GeoCase cases[] = {
      // 38 mm roll, 40 mm label (>= 34.97 mm printable width): BambuTagger sends it
      // rotated 90 deg CCW, Auto turns it back clockwise.
      {"38", 472, 40, 30, ORIENT_AUTO, 0, 0, 274, 240, 23, 0},
      // 400 rows are below the 413-dot threshold: Auto leaves the raster unchanged.
      {"38", 400, 40, 30, ORIENT_AUTO, 0, 0, 248, 240, 36, 0},
      // Explicit 90 deg clockwise fixes a label that was printed rotated to the left.
      {"38", 400, 40, 30, ORIENT_CW, 0, 0, 232, 240, 44, 0},
      // 50 mm roll, 30 mm label (< 46.9 mm): reads across the tape, no rotation.
      {"50", 354, 48, 30, ORIENT_AUTO, 0, 0, 375, 240, 4, 0},
      // 29 x 90 mm die-cut reads along the tape: Auto rotates it clockwise.
      {"29x90", 991, 48, 30, ORIENT_AUTO, 0, 0, 384, 119, 0, 60},
      // Explicit counter-clockwise turn of a 50 x 30 mm label.
      {"50", 354, 48, 30, ORIENT_CCW, 0, 0, 153, 240, 115, 0},
      // Fill mode: the 90 deg-turned 38 mm job fills 40 x 28 mm inside a 40 x 30 mm
      // label (1 mm safety margin all around), so it uses the label width and stays inside.
      {"38", 400, 40, 30, ORIENT_CW, 1, 1, 304, 224, 8, 8},
      // Fill mode without margin: the complete printable area.
      {"38", 400, 40, 30, ORIENT_CW, 1, 0, 320, 240, 0, 0},
      // Fill mode with 2 mm margin.
      {"38", 400, 40, 30, ORIENT_CW, 1, 2, 288, 208, 16, 16},
      // Proportional mode with a 1 mm margin: height-limited, 28 mm tall, centred.
      {"50", 354, 48, 30, ORIENT_AUTO, 0, 1, 351, 224, 16, 8},
  };

  for (const GeoCase& c : cases) {
    const TapeSpec* tape = findTapeSpec(c.tape);
    CHECK(tape != nullptr);
    if (!tape) continue;
    TargetConfig cfg;
    cfg.rollWidthMm = 50;
    cfg.printWidthMm = c.printW;
    cfg.labelHeightMm = c.labelH;
    cfg.orientation = c.orientation;
    cfg.fitMode = c.fitMode;
    cfg.marginMm = c.marginMm;
    QLPageConverter conv;
    conv.setTarget(cfg);
    std::string err;
    CHECK(conv.beginPage(*tape, c.rows, false, &err));
    uint8_t region[90] = {0};
    for (uint16_t x = 0; x < tape->printableDots; ++x) {
      uint16_t pin = static_cast<uint16_t>(tape->leftMarginPins + tape->printableDots - 1 - x);
      region[pin >> 3] |= static_cast<uint8_t>(0x80u >> (pin & 7));
    }
    for (uint32_t y = 0; y < c.rows; ++y) conv.addLine(region);
    ConvertStats s = conv.finishPage();
    CHECK(s.ok);
    CHECK_EQ_INT(s.contentWidth, c.expW);
    CHECK_EQ_INT(s.contentHeight, c.expH);
    CHECK_EQ_INT(s.offsetX, c.expX);
    CHECK_EQ_INT(s.offsetY, c.expY);
    const auto& bmp = conv.bitmap();
    const uint16_t wb = conv.widthBytes();
    const uint16_t outW = static_cast<uint16_t>(c.printW) * 8;
    const uint16_t outH = static_cast<uint16_t>(c.labelH) * 8;
    CHECK(rowAllBlack(bmp, wb, c.expY + c.expH / 2, c.expX, c.expX + c.expW));
    if (c.expX > 0) CHECK(!isBlack(bmp, wb, c.expX - 1, c.expY + c.expH / 2));
    if (c.expX + c.expW < outW) CHECK(!isBlack(bmp, wb, c.expX + c.expW, c.expY + c.expH / 2));
    if (c.expY > 0) CHECK(rowAllWhite(bmp, wb, c.expY - 1, 0, outW));
    if (c.expY + c.expH < outH) CHECK(rowAllWhite(bmp, wb, c.expY + c.expH, 0, outW));
  }

  // Direction check with an asymmetric marker in the source top-left corner:
  // a clockwise turn moves it to the top-right, counter-clockwise to the bottom-left.
  const TapeSpec* tape = findTapeSpec("12");
  const PixelFn corner = [](uint16_t x, uint16_t y) { return x < 30 && y < 40; };
  std::vector<std::vector<uint8_t>> lines;
  for (uint32_t y = 0; y < 142; ++y) lines.push_back(makeQlLine(*tape, y, corner));

  auto runDirected = [&](uint8_t orientation, QLPageConverter& conv) {
    TargetConfig cfg;
    cfg.printWidthMm = 48;
    cfg.labelHeightMm = 30;
    cfg.orientation = orientation;
    cfg.marginMm = 0;
    conv.setTarget(cfg);
    std::string err;
    CHECK(conv.beginPage(*tape, 142, false, &err));
    for (const auto& l : lines) conv.addLine(l.data());
    return conv.finishPage();
  };

  {
    QLPageConverter conv;
    ConvertStats s = runDirected(ORIENT_CW, conv);
    CHECK(s.ok);
    CHECK_EQ_INT(s.contentWidth, 96);
    CHECK_EQ_INT(s.contentHeight, 72);
    CHECK_EQ_INT(s.offsetX, 144);
    CHECK_EQ_INT(s.offsetY, 84);
    const auto& bmp = conv.bitmap();
    CHECK(isBlack(bmp, 48, 144 + 96 - 10, 84 + 10));       // source top-left -> display top-right
    CHECK(!isBlack(bmp, 48, 144 + 10, 84 + 10));           // display top-left is empty
    CHECK(!isBlack(bmp, 48, 144 + 10, 84 + 72 - 10));      // display bottom-left is empty
    CHECK(!isBlack(bmp, 48, 144 + 96 - 10, 84 + 72 - 10)); // display bottom-right is empty
  }
  {
    QLPageConverter conv;
    ConvertStats s = runDirected(ORIENT_CCW, conv);
    CHECK(s.ok);
    CHECK_EQ_INT(s.contentWidth, 96);
    CHECK_EQ_INT(s.contentHeight, 72);
    CHECK_EQ_INT(s.offsetX, 144);
    CHECK_EQ_INT(s.offsetY, 84);
    const auto& bmp = conv.bitmap();
    CHECK(isBlack(bmp, 48, 144 + 10, 84 + 72 - 10));       // source top-left -> display bottom-left
    CHECK(!isBlack(bmp, 48, 144 + 10, 84 + 10));
    CHECK(!isBlack(bmp, 48, 144 + 96 - 10, 84 + 10));
    CHECK(!isBlack(bmp, 48, 144 + 96 - 10, 84 + 72 - 10));
  }
}

void testHighResAndTruncatedPages() {
  const TapeSpec* tape = findTapeSpec("50");
  TargetConfig cfg;
  cfg.printWidthMm = 48; cfg.labelHeightMm = 30;
  cfg.orientation = ORIENT_0;
  cfg.marginMm = 0;
  QLPageConverter conv;
  conv.setTarget(cfg);
  std::string err;
  // 600 dpi in feed direction: 708 rows are still 30 mm.
  CHECK(conv.beginPage(*tape, 708, true, &err));
  uint8_t region[90] = {0};
  for (uint16_t x = 0; x < tape->printableDots; ++x) {
    uint16_t pin = static_cast<uint16_t>(tape->leftMarginPins + tape->printableDots - 1 - x);
    region[pin >> 3] |= static_cast<uint8_t>(0x80u >> (pin & 7));
  }
  for (int y = 0; y < 708; ++y) conv.addLine(region);
  ConvertStats s = conv.finishPage();
  CHECK(s.ok);
  CHECK_EQ_INT(s.contentWidth, 375);
  CHECK_EQ_INT(s.contentHeight, 240);
  CHECK_EQ_INT(s.offsetX, 4);
  CHECK_EQ_INT(s.offsetY, 0);

  // Truncated page: announces 354 lines, sends 100, then the print command.
  CHECK(conv.beginPage(*tape, 354, false, &err));
  for (int y = 0; y < 100; ++y) conv.addLine(region);
  s = conv.finishPage();
  CHECK(s.ok);
  CHECK_EQ_INT(s.declaredRows, 354);
  CHECK_EQ_INT(s.receivedRows, 100);
  const auto& bmp = conv.bitmap();
  // 100 source rows -> ~68 output rows.
  CHECK(isBlack(bmp, 48, 4, 0));
  CHECK(isBlack(bmp, 48, 4, 67));
  CHECK(!isBlack(bmp, 48, 4, 70));
  CHECK(rowAllWhite(bmp, 48, 200, 0, 384));

  // Invalid pages are rejected, not crashed on.
  CHECK(!conv.beginPage(*tape, 0, false, &err));
  CHECK(!conv.finishPage().ok);
}

void testTsplHeaders() {
  TargetConfig cfg;
  cfg.rollWidthMm = 50; cfg.printWidthMm = 48; cfg.labelHeightMm = 30; cfg.gapMm = 2;
  cfg.mediaMode = 0; cfg.density = 8; cfg.speed = 3; cfg.sendMediaSetup = true;
  std::string expected =
      "SIZE 50 mm,30 mm\r\n"
      "GAP 2 mm,0 mm\r\n"
      "DIRECTION 0,0\r\n"
      "REFERENCE 0,0\r\n"
      "DENSITY 8\r\n"
      "OFFSET 0 mm\r\n"
      "SPEED 3\r\n"
      "CLS\r\n"
      "BITMAP 0,0,48,240,1,";
  CHECK(buildTsplHeader(cfg, 48, 240) == expected);
  CHECK(buildTsplFooter() == "\r\nPRINT 1,1\r\n");

  cfg.sendMediaSetup = false;
  CHECK(buildTsplHeader(cfg, 40, 240) == "DENSITY 8\r\nSPEED 3\r\nCLS\r\nBITMAP 0,0,40,240,1,");

  cfg.sendMediaSetup = true;
  cfg.mediaMode = 1; cfg.gapMm = 3; cfg.density = 0; cfg.speed = 12;
  std::string bline = buildTsplHeader(cfg, 48, 200);
  CHECK(bline.find("BLINE 3 mm,0 mm\r\n") != std::string::npos);
  CHECK(bline.find("DENSITY 0\r\n") != std::string::npos);
  CHECK(bline.find("SPEED 12\r\n") != std::string::npos);
  CHECK(bline.find("BITMAP 0,0,48,200,1,") != std::string::npos);

  cfg.mediaMode = 2;
  CHECK(buildTsplHeader(cfg, 48, 200).find("GAP 0 mm,0 mm\r\n") != std::string::npos);
}

void testBixolonProtocol() {
  // GS v 0 header: normal mode, 48 bytes wide, 240 rows.
  std::vector<uint8_t> hdr = buildEscPosRasterHeader(48, 240);
  CHECK_EQ_INT(hdr.size(), 8);
  CHECK_EQ_INT(hdr[0], 0x1D);
  CHECK_EQ_INT(hdr[1], 0x76);
  CHECK_EQ_INT(hdr[2], 0x30);
  CHECK_EQ_INT(hdr[3], 0x00);
  CHECK_EQ_INT(hdr[4], 48);
  CHECK_EQ_INT(hdr[5], 0);
  CHECK_EQ_INT(hdr[6], 240);
  CHECK_EQ_INT(hdr[7], 0);
  std::vector<uint8_t> hdr2 = buildEscPosRasterHeader(48, 0x0123);
  CHECK_EQ_INT(hdr2[6], 0x23);
  CHECK_EQ_INT(hdr2[7], 0x01);

  // 40 mm (320 dots = 40 bytes) centred in 384 dots => 4 bytes white each side.
  // Source polarity: 0 = black in QL bitmap, output 1 = black in ESC/POS.
  uint8_t src40[40];
  memset(src40, 0xFF, sizeof(src40));  // all white
  src40[0] = 0x7F;                     // first dot black
  uint8_t dst[48];
  buildEscPosRasterRow(src40, 40, dst);
  CHECK_EQ_INT(dst[0], 0x00); CHECK_EQ_INT(dst[3], 0x00);
  CHECK_EQ_INT(dst[4], 0x80);  // first source dot -> first dot of centred area
  CHECK_EQ_INT(dst[5], 0x00);
  CHECK_EQ_INT(dst[44], 0x00); CHECK_EQ_INT(dst[47], 0x00);

  // Full 48-byte row is not padded and inverts every bit.
  uint8_t src48[48];
  memset(src48, 0xFF, sizeof(src48));
  src48[47] = 0xFE;  // last dot black
  buildEscPosRasterRow(src48, 48, dst);
  CHECK_EQ_INT(dst[0], 0x00);
  CHECK_EQ_INT(dst[46], 0x00);
  CHECK_EQ_INT(dst[47], 0x01);

  // 47 bytes (376 dots) => offset 4 dots, i.e. nibble shift into the canvas.
  uint8_t src47[47];
  memset(src47, 0xFF, sizeof(src47));
  src47[0] = 0x7F;  // first dot black => canvas dot 4 => 0x08 in byte 0
  buildEscPosRasterRow(src47, 47, dst);
  CHECK_EQ_INT(dst[0], 0x08);

  // Footer: label mode uses CR, receipt mode ESC J n (mm -> 0.125 mm dots).
  CHECK(buildEscPosRasterFooter(0, 3) == std::vector<uint8_t>{0x0D});
  CHECK(buildEscPosRasterFooter(1, 3) == std::vector<uint8_t>{0x0D});
  CHECK(buildEscPosRasterFooter(2, 3) == (std::vector<uint8_t>{0x1B, 0x4A, 24}));
  CHECK(buildEscPosRasterFooter(2, 0) == (std::vector<uint8_t>{0x1B, 0x4A, 0}));

  // Init/mode commands: ESC @ (default receipt) + BS L L for label mode.
  CHECK(buildBixolonInitCommand(0) == (std::vector<uint8_t>{0x1B, 0x40, 0x08, 0x4C, 0x4C}));
  CHECK(buildBixolonInitCommand(1) == (std::vector<uint8_t>{0x1B, 0x40, 0x08, 0x4C, 0x4C}));
  CHECK(buildBixolonInitCommand(2) == (std::vector<uint8_t>{0x1B, 0x40}));
  CHECK(buildBixolonCalibrateCommand() ==
        (std::vector<uint8_t>{0x1B, 0x40, 0x08, 0x4C, 0x4C, 0x08, 0x4C, 0x41}));
}

struct CollectSink : QLRowSink {
  std::vector<uint8_t> rows;
  bool emitRow(const uint8_t* row, uint16_t widthBytes) override {
    rows.insert(rows.end(), row, row + widthBytes);
    return true;
  }
};

void testStreamingMatchesBuffered() {
  const TapeSpec* tape = findTapeSpec("38");
  TargetConfig cfg;
  cfg.rollWidthMm = 42; cfg.printWidthMm = 40; cfg.labelHeightMm = 30; cfg.gapMm = 2;
  cfg.mediaMode = 0; cfg.orientation = ORIENT_0; cfg.fitMode = 0; cfg.marginMm = 1;
  CHECK(!willRotate(cfg, *tape, 354));
  TargetConfig cfg90 = cfg; cfg90.orientation = ORIENT_CW;
  CHECK(willRotate(cfg90, *tape, 354));
  CHECK(!willRotate(cfg, *tape, 554));  // Auto resolves to 90 for 50mm band (tested below)

  const uint32_t kLines = 354;
  std::vector<uint8_t> raw(kLines * 90);
  for (uint32_t y = 0; y < kLines; ++y) {
    for (int x = 0; x < 90; ++x) {
      const bool ink = ((x * 7 + static_cast<int>(y) * 3) % 97) < 23;
      raw[y * 90 + x] = ink ? 0x00 : 0xFF;
    }
  }

  QLPageConverter buffered;
  buffered.setTarget(cfg);
  std::string err;
  CHECK(buffered.beginPage(*tape, kLines, false, &err));
  for (uint32_t y = 0; y < kLines; ++y) buffered.addLine(raw.data() + y * 90);
  ConvertStats bs = buffered.finishPage();
  CHECK(bs.ok);
  CHECK_EQ_INT(buffered.bitmap().size(), 40u * 240u);

  CollectSink sink;
  QLPageConverter streamed;
  streamed.setTarget(cfg);
  streamed.setRowSink(&sink);
  CHECK(streamed.beginPage(*tape, kLines, false, &err));
  CHECK(streamed.streamingActive());
  for (uint32_t y = 0; y < kLines; ++y) streamed.addLine(raw.data() + y * 90);
  ConvertStats ss = streamed.finishPage();
  CHECK(ss.ok);
  CHECK_EQ_INT(streamed.bitmap().size(), 0u);
  CHECK_EQ_INT(sink.rows.size(), 40u * 240u);
  CHECK(sink.rows == buffered.bitmap());

  // Same check with the Bixolon default width 48 mm (384 dots) and receipt mode.
  TargetConfig wide = cfg; wide.printWidthMm = 48; wide.rollWidthMm = 57; wide.mediaMode = 2;
  QLPageConverter bufferedWide;
  bufferedWide.setTarget(wide);
  CHECK(bufferedWide.beginPage(*tape, kLines, false, &err));
  for (uint32_t y = 0; y < kLines; ++y) bufferedWide.addLine(raw.data() + y * 90);
  CHECK(bufferedWide.finishPage().ok);
  CollectSink sinkWide;
  QLPageConverter streamedWide;
  streamedWide.setTarget(wide);
  streamedWide.setRowSink(&sinkWide);
  CHECK(streamedWide.beginPage(*tape, kLines, false, &err));
  for (uint32_t y = 0; y < kLines; ++y) streamedWide.addLine(raw.data() + y * 90);
  CHECK(streamedWide.finishPage().ok);
  CHECK_EQ_INT(sinkWide.rows.size(), 48u * 240u);
  CHECK(sinkWide.rows == bufferedWide.bitmap());
}

void testParserIgnoresNoiseAndReset() {
  const TapeSpec* tape = findTapeSpec("50");
  TargetConfig cfg;
  Pipeline pipe(*tape, cfg);
  QLStreamParser parser(pipe);
  // Noise, invalidate bytes, random bytes, unknown ESC i X, then a status request.
  const uint8_t noise[] = {0x00, 0x00, 0x55, 0xFF, 0x1B, 0x69, 0x58, 0x47, 0x1B, 0x69, 0x53, 0x00};
  parser.feed(noise, sizeof(noise));
  CHECK_EQ_INT(pipe.statusRequests, 1);
  CHECK_EQ_INT(pipe.endCount, 0);
  // ESC @ cancels a partially started page.
  std::vector<uint8_t> job;
  appendPreamble(job, false);
  appendPage(job, *tape, 20, [](uint16_t, uint16_t) { return true; }, false, false, true);
  // Corrupt the final print command by feeding ESC @ instead.
  job.back() = 0x1B;
  job.push_back('@');
  parser.feed(job.data(), job.size());
  parser.feed(noise, sizeof(noise));
  CHECK_EQ_INT(pipe.statusRequests, 2);
  // Both pages never reached a print command.
  CHECK_EQ_INT(pipe.endCount, 0);
}

}  // namespace

int main() {
  testTapeSpecsAndStatus();
  testPackBits();
  testStreamParserAndCompressedJob();
  testTwoPagesUncompressedIntermediate();
  testFullBlackGeometryForTapes();
  testOrientationModes();
  testHighResAndTruncatedPages();
  testTsplHeaders();
  testBixolonProtocol();
  testStreamingMatchesBuffered();
  testParserIgnoresNoiseAndReset();

  printf("%d checks, %d failures\n", gChecks, gFails);
  return gFails == 0 ? 0 : 1;
}
