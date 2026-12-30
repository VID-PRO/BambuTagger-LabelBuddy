// Brother QL-600 raster protocol -> CT221B bitmap conversion core.
//
// This file is deliberately free of Arduino dependencies so it can be built and
// tested on a normal PC (see test/test_core.cpp).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace labelbuddy {

// --------------------------------------------------------------------------
// Brother QL media table (QL-600 / QL-800 family, 300 dpi, 720-pin head).
// Values mirror Brother's Raster Command Reference and brother_ql.
// --------------------------------------------------------------------------
struct TapeSpec {
  const char* id;                 // BambuTagger/Bambuddy tape id, e.g. "50" or "62x29"
  const char* label;              // Human readable description (German UI)
  uint8_t widthMm;                // Media width byte reported in QL status / ESC i z
  uint8_t lengthMm;               // 0 for continuous tape, else die-cut length
  uint16_t printableDots;         // Printable width in 300 dpi dots
  uint16_t leftMarginPins;        // Offset of the printable area inside the 720-pin line
  uint16_t printableLengthDots;   // Fixed printable length in 300 dpi dots (die-cut), else 0
  uint16_t feedMarginDots;        // ESC i d feed margin used by QL drivers (35 = 3 mm)
  uint8_t mediaType;              // 0x0A continuous, 0x0B die-cut
};

const TapeSpec* tapeSpecs(size_t& count);
const TapeSpec* findTapeSpec(const char* id);

// --------------------------------------------------------------------------
// CT221B target media / print settings.
// --------------------------------------------------------------------------
enum Orientation : uint8_t {
  ORIENT_AUTO = 0,  // Undo BambuTagger/Bambuddy's 90 deg CCW turn for labels reading along the tape
  ORIENT_0 = 1,     // Use the QL raster as-is (like a real QL printer)
  ORIENT_CW = 2,    // Rotate 90 degrees clockwise
  ORIENT_CCW = 3,   // Rotate 90 degrees counter-clockwise
};

struct TargetConfig {
  uint8_t rollWidthMm = 50;      // Physical label roll width (TSPL SIZE width)
  uint8_t printWidthMm = 48;     // Printable width in mm; also bytes per BITMAP row (1 byte = 8 dots)
  uint16_t labelHeightMm = 30;   // Label length in mm; rows = labelHeightMm * 8
  uint8_t gapMm = 2;             // Gap / black-mark distance for TSPL media setup
  uint8_t mediaMode = 0;         // 0 = gap paper, 1 = black mark, 2 = continuous
  uint8_t density = 8;           // TSPL DENSITY (0..15)
  uint8_t speed = 3;             // TSPL SPEED (1..12)
  bool sendMediaSetup = true;    // Send SIZE/GAP/... before each label (like the Clabel app)
  uint8_t orientation = ORIENT_AUTO;  // See Orientation enum
  uint8_t fitMode = 0;           // 0 = contain (keep aspect ratio), 1 = stretch to fill the label area
  uint8_t marginMm = 1;          // Safety margin on all sides in mm (0..10)

  uint16_t outWidthDots() const { return static_cast<uint16_t>(printWidthMm) * 8u; }
  uint16_t outHeightRows() const { return labelHeightMm * 8u; }
};

// CT221B TSPL command fragments. The printer expects BITMAP's width argument in
// BYTES (one byte = 8 dots), matching the vendor driver and the Android/iOS app.
std::string buildTsplHeader(const TargetConfig& cfg, uint16_t widthBytes, uint16_t rows);
std::string buildTsplFooter();

// Resolves Auto/0/90/90 to the effective rotation. Returns true for quarter turns.
bool willRotate(const TargetConfig& target, const TapeSpec& tape, uint32_t rasterLines);

// --------------------------------------------------------------------------
// QL status block (32 bytes, starts 80 20 42).
// --------------------------------------------------------------------------
constexpr uint8_t kQlError1NoMedia = 0x01;
constexpr uint8_t kQlError1EndOfMedia = 0x02;
constexpr uint8_t kQlError1PrinterOff = 0x20;
constexpr uint8_t kQlError2ReplaceMedia = 0x01;
constexpr uint8_t kQlError2CommError = 0x04;
constexpr uint8_t kQlError2CoverOpen = 0x10;
constexpr uint8_t kQlError2MediaFeed = 0x40;
constexpr uint8_t kQlError2System = 0x80;

constexpr uint8_t kQlStatusReply = 0x00;
constexpr uint8_t kQlStatusCompleted = 0x01;
constexpr uint8_t kQlStatusError = 0x02;
constexpr uint8_t kQlStatusTurnedOff = 0x04;

void buildQlStatus(uint8_t out[32], const TapeSpec& tape, uint8_t statusType = kQlStatusReply,
                   uint8_t err1 = 0, uint8_t err2 = 0);

// --------------------------------------------------------------------------
// Streaming QL raster page -> CT221B 1-bpp bitmap converter.
//
// Only the target bitmap is stored (48 bytes x label rows). QL source lines are
// consumed one at a time, resampled from 300 dpi to 203 dpi with an area filter
// and centred without upscaling. Nothing from the QL page is buffered.
// --------------------------------------------------------------------------
struct ConvertStats {
  bool ok = false;
  uint32_t declaredRows = 0;
  uint32_t receivedRows = 0;
  uint16_t contentWidth = 0;   // Content size in CT221B dots (203 dpi)
  uint16_t contentHeight = 0;
  uint16_t offsetX = 0;
  uint16_t offsetY = 0;
  float scale = 0.0f;          // 1.0 = physically 1:1, <1 = shrunk to fit
  const char* error = nullptr;
};

// Optional streaming sink for non-rotated pages: receives complete 1-bpp rows
// (0 = black, 1 = white, MSB first, widthBytes bytes per row) in output order.
// Used by the Bixolon backend to avoid buffering the full label bitmap on the
// memory-constrained Atom Lite.
class QLRowSink {
 public:
  virtual ~QLRowSink() = default;
  virtual bool emitRow(const uint8_t* row, uint16_t widthBytes) = 0;
};

class QLPageConverter {
 public:
  static constexpr uint16_t kMaxWidthDots = 48 * 8;  // 48 mm print head
  static constexpr uint16_t kMaxWidthBytes = 48;

  QLPageConverter();

  void setTarget(const TargetConfig& target);
  const TargetConfig& target() const { return target_; }
  void setRowSink(QLRowSink* sink) { rowSink_ = sink; }
  bool streamingActive() const { return streaming_; }

  bool beginPage(const TapeSpec& tape, uint32_t rasterLines, bool highRes, std::string* error = nullptr);
  void addLine(const uint8_t raw[90]);
  void addZeroLine();
  ConvertStats finishPage();
  // Frees the per-page buffers after the bitmap has been sent to the printer.
  void releaseBuffers();

  bool active() const { return active_; }
  const std::vector<uint8_t>& bitmap() const { return bitmap_; }
  uint16_t widthBytes() const { return target_.printWidthMm; }
  uint16_t rows() const { return target_.outHeightRows(); }

 private:
  void processLine(const uint8_t raw[90]);
  void finalizeCurrentSlot();

  TargetConfig target_;
  const TapeSpec* tape_ = nullptr;
  bool active_ = false;
  bool rotated90_ = false;   // 90-degree rotation active (CW or CCW)
  bool reverseX_ = false;    // For CCW: display rows map to reversed source columns
  uint8_t effectiveOrientation_ = ORIENT_0;

  uint16_t outW_ = 0;
  uint16_t outH_ = 0;
  uint16_t contentW_ = 0;    // Content size in display orientation (CT221B dots)
  uint16_t contentH_ = 0;
  uint16_t offsetX_ = 0;
  uint16_t offsetY_ = 0;
  uint32_t declaredRows_ = 0;
  uint32_t receivedRows_ = 0;
  double dySpan_ = 1.0;
  float scale_ = 0.0f;

  // Streaming dimension: for 0 deg the slots are display rows, for 90 deg the
  // slots are display columns. Every incoming QL line advances one slot.
  uint16_t streamSlots_ = 0;  // contentH_ (0 deg) or contentW_ (90 deg)
  uint16_t spanDots_ = 0;     // contentW_ (0 deg) or contentH_ (90 deg)

  std::vector<float> accum_;
  std::vector<float> carry_;

  uint32_t currentSlot_ = 0;
  double currentStart_ = 0.0;
  double currentEnd_ = 0.0;
  std::vector<uint8_t> bitmap_;

  QLRowSink* rowSink_ = nullptr;
  bool streaming_ = false;
  bool sinkError_ = false;
  uint16_t rowsEmitted_ = 0;

  static constexpr float kBlackThreshold = 0.38f;
};

// --------------------------------------------------------------------------
// Incremental parser for the QL raster byte stream.
// --------------------------------------------------------------------------
struct QLPageHeader {
  uint8_t validFlags = 0;
  uint8_t mediaType = 0;
  uint8_t mediaWidthMm = 0;
  uint8_t mediaLengthMm = 0;
  uint32_t rasterLines = 0;
  uint8_t startPage = 0;
  uint8_t raw[10] = {0};
  uint8_t compression = 0;  // 0 = none, 2 = TIFF PackBits
  uint16_t marginDots = 0;
  bool highRes = false;
  bool autoCut = false;
  bool cutAtEnd = false;
};

class QLHandler {
 public:
  virtual ~QLHandler() = default;
  virtual void onInitialize() {}
  virtual void onMode(uint8_t mode) { (void)mode; }
  virtual void onStatusRequest() = 0;
  virtual void onPageBegin(const QLPageHeader& header) = 0;
  virtual void onRasterLine(const uint8_t line[90]) = 0;
  virtual void onZeroLine() = 0;
  virtual void onPageEnd(bool finalPage) = 0;
};

class QLStreamParser {
 public:
  explicit QLStreamParser(QLHandler& handler);

  void reset();
  void feed(const uint8_t* data, size_t len);
  void feedByte(uint8_t b);
  bool pageActive() const { return pageActive_; }

  uint32_t statusRequests() const { return statusRequests_; }

 private:
  enum class State : uint8_t {
    Command,
    Esc,
    EscI,
    ReadMode,
    ReadPageInfo,
    ReadAutoCut,
    ReadCutEvery,
    ReadExpanded,
    ReadMargin,
    ReadAutoStatus,
    ReadBaud,
    ReadCompression,
    RasterHeader0,
    RasterHeader1,
    RasterPayload,
  };

  void handleCompletePageInfo();
  void handleRasterLine();
  void ensurePageStarted();
  void writeDataByte(uint8_t b);

  QLHandler& handler_;
  State state_ = State::Command;

  QLPageHeader pending_{};
  bool pagePending_ = false;
  bool pageActive_ = false;

  uint8_t compressionMode_ = 0;
  bool highRes_ = false;
  bool cutAtEnd_ = true;
  bool autoCut_ = false;
  uint16_t marginDots_ = 0;

  uint8_t scratch_[10] = {0};
  uint8_t scratchLen_ = 0;
  uint8_t scratchNeed_ = 0;

  uint8_t rasterS_ = 0;
  uint8_t rasterN_ = 0;
  uint16_t rasterPos_ = 0;
  uint8_t rasterRaw_[256] = {0};

  uint32_t statusRequests_ = 0;
};

// Decode TIFF PackBits (as used by Brother's M 02 mode). dst is zero-filled and
// always exactly dstLen bytes; returns the number of produced bytes (before
// any zero padding).
size_t decodePackBits(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t dstLen);

}  // namespace labelbuddy
