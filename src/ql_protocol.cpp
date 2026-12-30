#include "ql_protocol.h"

#include <math.h>
#include <string.h>

#include <algorithm>

namespace labelbuddy {

namespace {

constexpr TapeSpec kTapes[] = {
    // id       label                                    width len dots margin plen feed type
    {"12", "12 mm Endlosband", 12, 0, 106, 29, 0, 35, 0x0A},
    {"29", "29 mm Endlosband", 29, 0, 306, 6, 0, 35, 0x0A},
    {"38", "38 mm Endlosband", 38, 0, 413, 12, 0, 35, 0x0A},
    {"50", "50 mm Endlosband (DK-22223)", 50, 0, 554, 12, 0, 35, 0x0A},
    {"54", "54 mm Endlosband", 54, 0, 590, 0, 0, 35, 0x0A},
    {"62", "62 mm Endlosband", 62, 0, 696, 12, 0, 35, 0x0A},
    {"29x90", "29 x 90 mm Etiketten (DK-11201)", 29, 90, 306, 6, 991, 0, 0x0B},
    {"62x29", "62 x 29 mm Etiketten (DK-11209)", 62, 29, 696, 12, 271, 0, 0x0B},
};

inline void appendUInt(std::string& s, unsigned value) {
  char buf[12];
  size_t n = 0;
  if (value == 0) {
    s.push_back('0');
    return;
  }
  while (value > 0 && n < sizeof(buf)) {
    buf[n++] = static_cast<char>('0' + value % 10);
    value /= 10;
  }
  while (n > 0) s.push_back(buf[--n]);
}

inline float overlap(float lo1, float hi1, float lo2, float hi2) {
  float lo = lo1 > lo2 ? lo1 : lo2;
  float hi = hi1 < hi2 ? hi1 : hi2;
  return hi > lo ? hi - lo : 0.0f;
}

}  // namespace

const TapeSpec* tapeSpecs(size_t& count) {
  count = sizeof(kTapes) / sizeof(kTapes[0]);
  return kTapes;
}

const TapeSpec* findTapeSpec(const char* id) {
  if (!id) return nullptr;
  for (const TapeSpec& t : kTapes) {
    if (strcmp(t.id, id) == 0) return &t;
  }
  return nullptr;
}

std::string buildTsplHeader(const TargetConfig& cfg, uint16_t widthBytes, uint16_t rows) {
  std::string h;
  h.reserve(200);
  if (cfg.sendMediaSetup) {
    h += "SIZE ";
    appendUInt(h, cfg.rollWidthMm);
    h += " mm,";
    appendUInt(h, cfg.labelHeightMm);
    h += " mm\r\n";
    if (cfg.mediaMode == 2) {
      h += "GAP 0 mm,0 mm\r\n";
    } else if (cfg.mediaMode == 1) {
      h += "BLINE ";
      appendUInt(h, cfg.gapMm);
      h += " mm,0 mm\r\n";
    } else {
      h += "GAP ";
      appendUInt(h, cfg.gapMm);
      h += " mm,0 mm\r\n";
    }
    h += "DIRECTION 0,0\r\n";
    h += "REFERENCE 0,0\r\n";
  }
  h += "DENSITY ";
  appendUInt(h, cfg.density);
  h += "\r\n";
  if (cfg.sendMediaSetup) h += "OFFSET 0 mm\r\n";
  h += "SPEED ";
  appendUInt(h, cfg.speed);
  h += "\r\n";
  h += "CLS\r\n";
  h += "BITMAP 0,0,";
  appendUInt(h, widthBytes);
  h += ",";
  appendUInt(h, rows);
  h += ",1,";
  return h;
}

std::string buildTsplFooter() {
  return "\r\nPRINT 1,1\r\n";
}

void buildQlStatus(uint8_t out[32], const TapeSpec& tape, uint8_t statusType, uint8_t err1, uint8_t err2) {
  memset(out, 0, 32);
  out[0] = 0x80;  // print head mark
  out[1] = 0x20;  // size
  out[2] = 0x42;  // 'B'
  out[3] = 0x34;  // series code '4'
  out[4] = 0x47;  // model code 'G' = QL-600
  out[5] = 0x30;  // reserved '0'
  out[6] = 0x00;  // reserved (captured QL-600 status has 00 here)
  out[7] = 0x00;
  out[8] = err1;
  out[9] = err2;
  out[10] = tape.widthMm;
  out[11] = tape.mediaType;
  out[12] = 0x00;
  out[13] = 0x00;
  out[14] = 0x03;  // observed on a real QL-600 status response
  out[15] = 0x00;
  out[16] = 0x00;
  out[17] = tape.lengthMm;
  out[18] = statusType;
  out[19] = 0x00;  // phase type: waiting to receive / printing completed
  out[20] = 0x00;
  out[21] = 0x00;
  out[22] = 0x00;  // notification
  // bytes 23..31 stay zero
}

bool willRotate(const TargetConfig& target, const TapeSpec& tape, uint32_t rasterLines) {
  uint8_t orient = target.orientation;
  if (orient > ORIENT_CCW) orient = ORIENT_AUTO;
  if (orient == ORIENT_AUTO) {
    orient = (rasterLines >= tape.printableDots) ? ORIENT_CW : ORIENT_0;
  }
  return orient == ORIENT_CW || orient == ORIENT_CCW;
}

// ---------------------------------------------------------------------------
// QLPageConverter
// ---------------------------------------------------------------------------

QLPageConverter::QLPageConverter() = default;

void QLPageConverter::setTarget(const TargetConfig& target) {
  target_ = target;
  active_ = false;
}

bool QLPageConverter::beginPage(const TapeSpec& tape, uint32_t rasterLines, bool highRes, std::string* error) {
  auto fail = [&](const char* msg) {
    active_ = false;
    if (error) *error = msg;
    return false;
  };

  if (target_.printWidthMm == 0 || target_.printWidthMm > 48) return fail("Ungueltige Druckbreite (1..48 mm)");
  if (target_.labelHeightMm == 0 || target_.labelHeightMm > 300) return fail("Ungueltige Etikettenhoehe (1..300 mm)");
  if (rasterLines == 0) return fail("QL-Seite ohne Rasterzeilen");
  if (tape.printableDots == 0 || tape.leftMarginPins + tape.printableDots > 720) return fail("Ungueltiges QL-Band");

  tape_ = &tape;
  outW_ = target_.outWidthDots();
  outH_ = target_.outHeightRows();
  declaredRows_ = rasterLines;
  receivedRows_ = 0;

  // Orientation. "Auto" mirrors BambuTagger/Bambuddy's RollLayout rule: a
  // label at least as long as the printable tape width is drawn landscape and
  // sent rotated 90 degrees counter-clockwise, so it has to be turned back
  // clockwise to sit upright on a normal CT221B die-cut label.
  uint8_t orient = target_.orientation;
  if (orient > ORIENT_CCW) orient = ORIENT_AUTO;
  if (orient == ORIENT_AUTO) {
    orient = (rasterLines >= tape.printableDots) ? ORIENT_CW : ORIENT_0;
  }
  effectiveOrientation_ = orient;
  rotated90_ = (orient == ORIENT_CW || orient == ORIENT_CCW);
  reverseX_ = (orient == ORIENT_CCW);
  streaming_ = (rowSink_ != nullptr) && !rotated90_;
  sinkError_ = false;
  rowsEmitted_ = 0;

  // Physical size of the QL image in CT221B dots (8 dots/mm = 203.2 dpi).
  const double ctDpmm = 8.0;
  const double qlDpmm = 300.0 / 25.4;
  const double yDpmm = (highRes ? 600.0 : 300.0) / 25.4;
  double fitW, fitH;
  if (!rotated90_) {
    fitW = tape.printableDots * ctDpmm / qlDpmm;
    fitH = rasterLines * ctDpmm / yDpmm;
  } else {
    // A quarter turn swaps the physical width and height of the image.
    fitW = rasterLines * ctDpmm / yDpmm;
    fitH = tape.printableDots * ctDpmm / qlDpmm;
  }

  // Safety margin: keeps full-height content away from the label edges, where
  // the CT221B's gap sensor/registration can otherwise clip the last rows.
  uint16_t marginDots = static_cast<uint16_t>(target_.marginMm) * 8u;
  if (marginDots * 2u + 16u > outW_) marginDots = static_cast<uint16_t>((outW_ - 16u) / 2u);
  if (marginDots * 2u + 16u > outH_) marginDots = static_cast<uint16_t>((outH_ - 16u) / 2u);
  const uint16_t availW = static_cast<uint16_t>(outW_ - 2u * marginDots);
  const uint16_t availH = static_cast<uint16_t>(outH_ - 2u * marginDots);

  if (target_.fitMode == 1) {
    // Fill the usable label area in both dimensions (non-uniform stretch).
    contentW_ = availW;
    contentH_ = availH;
    offsetX_ = static_cast<uint16_t>((outW_ - contentW_) / 2);
    offsetY_ = static_cast<uint16_t>((outH_ - contentH_) / 2);
    const double sx = static_cast<double>(availW) / fitW;
    const double sy = static_cast<double>(availH) / fitH;
    scale_ = static_cast<float>(sx < sy ? sx : sy);
  } else {
    // Contain: never upscale, keep the aspect ratio, shrink only as needed.
    double s = 1.0;
    if (fitW > availW) s = std::min(s, availW / fitW);
    if (fitH > availH) s = std::min(s, availH / fitH);
    if (!(s > 0.0) || !isfinite(s)) return fail("Skalierung fehlgeschlagen");

    long cw = lround(fitW * s);
    long ch = lround(fitH * s);
    contentW_ = static_cast<uint16_t>(std::max(1L, std::min<long>(cw, availW)));
    contentH_ = static_cast<uint16_t>(std::max(1L, std::min<long>(ch, availH)));
    offsetX_ = static_cast<uint16_t>((outW_ - contentW_) / 2);
    offsetY_ = static_cast<uint16_t>((outH_ - contentH_) / 2);
    scale_ = static_cast<float>(s);
  }

  // Without rotation the incoming QL lines fill display rows; with a quarter
  // turn they fill display columns. In both cases the second axis is covered
  // by the xSpans_ x area filtering table.
  streamSlots_ = rotated90_ ? contentW_ : contentH_;
  spanDots_ = rotated90_ ? contentH_ : contentW_;
  dySpan_ = static_cast<double>(declaredRows_) / static_cast<double>(streamSlots_);

  try {
    if (streaming_) {
      std::vector<uint8_t>().swap(bitmap_);
    } else {
      bitmap_.assign(static_cast<size_t>(target_.printWidthMm) * outH_, 0xFF);
    }
    accum_.assign(spanDots_, 0.0f);
    carry_.assign(spanDots_, 0.0f);
  } catch (...) {
    return fail("Zu wenig RAM fuer das Druckbild");
  }

  if (streaming_) {
    uint8_t white[QLPageConverter::kMaxWidthBytes];
    memset(white, 0xFF, target_.printWidthMm);
    for (uint16_t r = 0; r < offsetY_; ++r) {
      if (!rowSink_->emitRow(white, target_.printWidthMm)) {
        sinkError_ = true;
        return fail("Uebertragung an den Bixolon fehlgeschlagen");
      }
      ++rowsEmitted_;
    }
  }

  currentSlot_ = 0;
  currentStart_ = 0.0;
  currentEnd_ = dySpan_;
  active_ = true;
  return true;
}

void QLPageConverter::addLine(const uint8_t raw[90]) {
  if (!active_) return;
  if (receivedRows_ >= declaredRows_) return;  // more lines than announced: ignore
  processLine(raw);
}

void QLPageConverter::addZeroLine() {
  static const uint8_t kZero[90] = {0};
  addLine(kZero);
}

void QLPageConverter::processLine(const uint8_t raw[90]) {
  // Undo Brother's raster layout: the input line covers 720 pins, the printable
  // area starts at leftMarginPins and the image is mirrored inside it.
  uint8_t upright[90] = {0};
  const uint16_t W = tape_->printableDots;
  const uint16_t M = tape_->leftMarginPins;
  for (uint16_t x = 0; x < W; ++x) {
    const uint16_t pin = static_cast<uint16_t>(M + W - 1 - x);
    const uint8_t bit = static_cast<uint8_t>((raw[pin >> 3] >> (7 - (pin & 7))) & 1u);
    if (bit) upright[x >> 3] |= static_cast<uint8_t>(0x80u >> (x & 7));
  }

  // Area coverage along the streaming axis (source rows become display rows at
  // 0 deg and display columns at a quarter turn). Consecutive slots have
  // adjacent, disjoint source ranges, so one accumulator for the current slot
  // and one carry buffer for the following slot are sufficient.
  const double lineStart = static_cast<double>(receivedRows_);
  const double lineEnd = lineStart + 1.0;
  const double wCur = std::max(0.0, std::min(lineEnd, currentEnd_) - std::max(lineStart, currentStart_));
  double wNext = 0.0;
  if (currentSlot_ + 1 < streamSlots_) {
    const double nextEnd = (static_cast<double>(currentSlot_) + 2.0) * dySpan_;
    wNext = std::max(0.0, std::min(lineEnd, nextEnd) - std::max(lineStart, currentEnd_));
  }

  // Area coverage along the axis that is derived from the source's x axis:
  // display columns for 0 deg, display rows for a quarter turn (CCW reversed).
  // The horizontal spans are computed on the fly, saving two buffers (~3.8 kB
  // at 48 mm) on the Atom Lite.
  for (uint16_t j = 0; j < spanDots_; ++j) {
    const float a = static_cast<float>(j * tape_->printableDots) / static_cast<float>(spanDots_);
    const float b = static_cast<float>((j + 1) * tape_->printableDots) / static_cast<float>(spanDots_);
    const int sx0 = static_cast<int>(floorf(a));
    const int sx1 = static_cast<int>(ceilf(b));
    float sum = 0.0f;
    for (int sx = sx0; sx < sx1; ++sx) {
      if (sx < 0 || sx >= W) continue;
      const int px = reverseX_ ? (W - 1 - sx) : sx;
      if (upright[px >> 3] & static_cast<uint8_t>(0x80u >> (px & 7))) {
        sum += overlap(static_cast<float>(sx), static_cast<float>(sx + 1), a, b);
      }
    }
    const float h = (b > a) ? sum / (b - a) : 0.0f;
    accum_[j] += h * static_cast<float>(wCur);
    carry_[j] += h * static_cast<float>(wNext);
  }
  ++receivedRows_;

  if (lineEnd + 1e-9 >= currentEnd_) {
    finalizeCurrentSlot();
    ++currentSlot_;
    if (currentSlot_ < streamSlots_) {
      currentStart_ = currentEnd_;
      currentEnd_ = (static_cast<double>(currentSlot_) + 1.0) * dySpan_;
      accum_.swap(carry_);
      std::fill(carry_.begin(), carry_.end(), 0.0f);
    }
  }
}

void QLPageConverter::finalizeCurrentSlot() {
  if (currentSlot_ >= streamSlots_) return;
  const float inv = static_cast<float>(1.0 / dySpan_);
  const uint16_t widthBytes = target_.printWidthMm;
  if (streaming_) {
    if (sinkError_) return;
    uint8_t row[QLPageConverter::kMaxWidthBytes];
    memset(row, 0xFF, widthBytes);
    for (uint16_t c = 0; c < spanDots_; ++c) {
      const float coverage = accum_[c] * inv;
      if (coverage < kBlackThreshold) continue;
      const uint16_t dstCol = static_cast<uint16_t>(offsetX_ + c);
      if (dstCol >= outW_) continue;
      row[dstCol >> 3] &= static_cast<uint8_t>(~(0x80u >> (dstCol & 7)));
    }
    if (!rowSink_->emitRow(row, widthBytes)) sinkError_ = true;
    ++rowsEmitted_;
    return;
  }
  for (uint16_t c = 0; c < spanDots_; ++c) {
    const float coverage = accum_[c] * inv;
    if (coverage < kBlackThreshold) continue;

    uint16_t dstRow = 0;
    uint16_t dstCol = 0;
    if (!rotated90_) {
      // 0 deg: slot is the display row, c is the display column.
      dstRow = static_cast<uint16_t>(offsetY_ + currentSlot_);
      dstCol = static_cast<uint16_t>(offsetX_ + c);
    } else if (!reverseX_) {
      // 90 deg clockwise: display column x = contentW-1-slot, row = c.
      dstRow = static_cast<uint16_t>(offsetY_ + c);
      dstCol = static_cast<uint16_t>(offsetX_ + (contentW_ - 1 - currentSlot_));
    } else {
      // 90 deg counter-clockwise: display column x = slot, row = c.
      dstRow = static_cast<uint16_t>(offsetY_ + c);
      dstCol = static_cast<uint16_t>(offsetX_ + currentSlot_);
    }
    if (dstRow >= outH_ || dstCol >= outW_) continue;
    bitmap_[static_cast<size_t>(dstRow) * widthBytes + (dstCol >> 3)] &=
        static_cast<uint8_t>(~(0x80u >> (dstCol & 7)));
  }
}

ConvertStats QLPageConverter::finishPage() {
  ConvertStats stats;
  stats.declaredRows = declaredRows_;
  stats.receivedRows = receivedRows_;
  stats.contentWidth = contentW_;
  stats.contentHeight = contentH_;
  stats.offsetX = offsetX_;
  stats.offsetY = offsetY_;
  stats.scale = scale_;
  if (!active_) {
    stats.ok = false;
    stats.error = "Keine aktive Seite";
    return stats;
  }
  if (receivedRows_ == 0) {
    active_ = false;
    stats.ok = false;
    stats.error = "Keine Rasterdaten empfangen";
    return stats;
  }
  // A truncated page still prints the slots that arrived; the missing part stays white.
  if (currentSlot_ < streamSlots_ && receivedRows_ > 0) {
    finalizeCurrentSlot();
    ++currentSlot_;
  }
  if (streaming_) {
    if (!sinkError_) {
      uint8_t white[QLPageConverter::kMaxWidthBytes];
      memset(white, 0xFF, target_.printWidthMm);
      while (rowsEmitted_ < outH_) {
        if (!rowSink_->emitRow(white, target_.printWidthMm)) {
          sinkError_ = true;
          break;
        }
        ++rowsEmitted_;
      }
    }
    if (sinkError_) {
      active_ = false;
      stats.ok = false;
      stats.error = "Uebertragung an den Bixolon fehlgeschlagen";
      return stats;
    }
  }
  active_ = false;
  stats.ok = true;
  return stats;
}

void QLPageConverter::releaseBuffers() {
  std::vector<uint8_t>().swap(bitmap_);
  std::vector<float>().swap(accum_);
  std::vector<float>().swap(carry_);
}

// ---------------------------------------------------------------------------
// PackBits
// ---------------------------------------------------------------------------

size_t decodePackBits(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t dstLen) {
  memset(dst, 0, dstLen);
  size_t si = 0;
  size_t di = 0;
  while (si < srcLen && di < dstLen) {
    const int8_t ctrl = static_cast<int8_t>(src[si++]);
    if (ctrl >= 0) {
      size_t n = static_cast<size_t>(ctrl) + 1;
      if (n > srcLen - si) n = srcLen - si;
      for (size_t k = 0; k < n; ++k) {
        const uint8_t v = src[si++];
        if (di < dstLen) dst[di++] = v;
      }
    } else if (ctrl != -128) {
      const size_t n = static_cast<size_t>(1 - static_cast<int>(ctrl));
      if (si >= srcLen) break;
      const uint8_t v = src[si++];
      for (size_t k = 0; k < n && di < dstLen; ++k) dst[di++] = v;
    }
  }
  return di;
}

// ---------------------------------------------------------------------------
// QLStreamParser
// ---------------------------------------------------------------------------

QLStreamParser::QLStreamParser(QLHandler& handler) : handler_(handler) {}

void QLStreamParser::reset() {
  state_ = State::Command;
  pending_ = QLPageHeader{};
  pagePending_ = false;
  pageActive_ = false;
  compressionMode_ = 0;
  highRes_ = false;
  cutAtEnd_ = true;
  autoCut_ = false;
  marginDots_ = 0;
  scratchLen_ = 0;
  scratchNeed_ = 0;
  rasterPos_ = 0;
  rasterN_ = 0;
  statusRequests_ = 0;
  memset(rasterRaw_, 0, sizeof(rasterRaw_));
}

void QLStreamParser::feed(const uint8_t* data, size_t len) {
  for (size_t i = 0; i < len; ++i) feedByte(data[i]);
}

void QLStreamParser::ensurePageStarted() {
  if (pageActive_) return;
  pending_.compression = compressionMode_;
  pending_.marginDots = marginDots_;
  pending_.highRes = highRes_;
  pending_.autoCut = autoCut_;
  pending_.cutAtEnd = cutAtEnd_;
  pageActive_ = true;
  handler_.onPageBegin(pending_);
}

void QLStreamParser::writeDataByte(uint8_t b) {
  if (scratchLen_ < sizeof(scratch_)) scratch_[scratchLen_] = b;
  ++scratchLen_;
}

void QLStreamParser::handleRasterLine() {
  if (!pagePending_ && !pageActive_) return;  // raster data without a page header
  ensurePageStarted();
  uint8_t line[90] = {0};
  if (compressionMode_ == 2) {
    decodePackBits(rasterRaw_, rasterN_, line, sizeof(line));
  } else {
    const size_t n = std::min<size_t>(rasterN_, sizeof(line));
    memcpy(line, rasterRaw_, n);
  }
  handler_.onRasterLine(line);
}

void QLStreamParser::feedByte(uint8_t b) {
  switch (state_) {
    case State::Command:
      switch (b) {
        case 0x1B:
          state_ = State::Esc;
          break;
        case 'M':
          scratchLen_ = 0;
          scratchNeed_ = 1;
          state_ = State::ReadCompression;
          break;
        case 'g':
          state_ = State::RasterHeader0;
          break;
        case 'Z':
          if (pagePending_ || pageActive_) {
            ensurePageStarted();
            handler_.onZeroLine();
          }
          break;
        case 0x0C:
        case 0x1A:
          if (pagePending_ || pageActive_) {
            ensurePageStarted();
            pageActive_ = false;
            pagePending_ = false;
            handler_.onPageEnd(b == 0x1A);
          }
          break;
        default:
          // 0x00 invalidate bytes and unknown commands are ignored.
          break;
      }
      break;

    case State::Esc:
      if (b == '@') {
        pagePending_ = false;
        pageActive_ = false;
        compressionMode_ = 0;
        highRes_ = false;
        marginDots_ = 0;
        handler_.onInitialize();
        state_ = State::Command;
      } else if (b == 'i') {
        state_ = State::EscI;
      } else if (b == 'M') {
        scratchLen_ = 0;
        scratchNeed_ = 1;
        state_ = State::ReadAutoCut;
      } else {
        state_ = State::Command;
      }
      break;

    case State::EscI:
      state_ = State::Command;
      switch (b) {
        case 'S':
          ++statusRequests_;
          handler_.onStatusRequest();
          break;
        case 'a':
          scratchLen_ = 0;
          scratchNeed_ = 1;
          state_ = State::ReadMode;
          break;
        case 'z':
          scratchLen_ = 0;
          scratchNeed_ = 10;
          state_ = State::ReadPageInfo;
          break;
        case 'M':
          scratchLen_ = 0;
          scratchNeed_ = 1;
          state_ = State::ReadAutoCut;
          break;
        case 'A':
          scratchLen_ = 0;
          scratchNeed_ = 1;
          state_ = State::ReadCutEvery;
          break;
        case 'K':
          scratchLen_ = 0;
          scratchNeed_ = 1;
          state_ = State::ReadExpanded;
          break;
        case 'd':
          scratchLen_ = 0;
          scratchNeed_ = 2;
          state_ = State::ReadMargin;
          break;
        case '!':
          scratchLen_ = 0;
          scratchNeed_ = 1;
          state_ = State::ReadAutoStatus;
          break;
        case 'B':
          scratchLen_ = 0;
          scratchNeed_ = 2;
          state_ = State::ReadBaud;
          break;
        default:
          break;
      }
      break;

    case State::ReadMode:
      if (scratchLen_ == 0) scratch_[0] = b;
      ++scratchLen_;
      if (scratchLen_ >= scratchNeed_) {
        const uint8_t mode = scratch_[0];
        if (mode != 1) {
          pagePending_ = false;
          pageActive_ = false;
        }
        handler_.onMode(mode);
        state_ = State::Command;
      }
      break;

    case State::ReadPageInfo:
      writeDataByte(b);
      if (scratchLen_ >= scratchNeed_) {
        memcpy(pending_.raw, scratch_, 10);
        pending_.validFlags = scratch_[0];
        pending_.mediaType = scratch_[1];
        pending_.mediaWidthMm = scratch_[2];
        pending_.mediaLengthMm = scratch_[3];
        pending_.rasterLines = static_cast<uint32_t>(scratch_[4]) |
                               (static_cast<uint32_t>(scratch_[5]) << 8) |
                               (static_cast<uint32_t>(scratch_[6]) << 16) |
                               (static_cast<uint32_t>(scratch_[7]) << 24);
        pending_.startPage = scratch_[8];
        compressionMode_ = 0;
        highRes_ = false;
        marginDots_ = 0;
        pagePending_ = true;
        pageActive_ = false;
        state_ = State::Command;
      }
      break;

    case State::ReadAutoCut:
      if (scratchLen_ == 0) scratch_[0] = b;
      ++scratchLen_;
      if (scratchLen_ >= scratchNeed_) {
        autoCut_ = (scratch_[0] & 0x40) != 0;
        state_ = State::Command;
      }
      break;

    case State::ReadCutEvery:
      if (scratchLen_ == 0) scratch_[0] = b;
      ++scratchLen_;
      if (scratchLen_ >= scratchNeed_) state_ = State::Command;
      break;

    case State::ReadExpanded:
      if (scratchLen_ == 0) scratch_[0] = b;
      ++scratchLen_;
      if (scratchLen_ >= scratchNeed_) {
        highRes_ = (scratch_[0] & 0x40) != 0;  // 600 dpi in feed direction
        cutAtEnd_ = (scratch_[0] & 0x08) != 0;
        state_ = State::Command;
      }
      break;

    case State::ReadMargin:
      writeDataByte(b);
      if (scratchLen_ >= scratchNeed_) {
        marginDots_ = static_cast<uint16_t>(scratch_[0]) | (static_cast<uint16_t>(scratch_[1]) << 8);
        state_ = State::Command;
      }
      break;

    case State::ReadAutoStatus:
    case State::ReadBaud:
      if (scratchLen_ == 0) scratch_[0] = b;
      ++scratchLen_;
      if (scratchLen_ >= scratchNeed_) state_ = State::Command;
      break;

    case State::ReadCompression:
      if (scratchLen_ == 0) scratch_[0] = b;
      ++scratchLen_;
      if (scratchLen_ >= scratchNeed_) {
        compressionMode_ = scratch_[0];
        state_ = State::Command;
      }
      break;

    case State::RasterHeader0:
      rasterS_ = b;
      state_ = State::RasterHeader1;
      break;

    case State::RasterHeader1:
      rasterN_ = b;
      rasterPos_ = 0;
      state_ = State::Command;
      if (rasterN_ > 0) {
        state_ = State::RasterPayload;
      } else if (pagePending_ || pageActive_) {
        uint8_t line[90] = {0};
        ensurePageStarted();
        handler_.onRasterLine(line);
      }
      break;

    case State::RasterPayload:
      if (rasterPos_ < sizeof(rasterRaw_)) rasterRaw_[rasterPos_] = b;
      ++rasterPos_;
      if (rasterPos_ >= rasterN_) {
        handleRasterLine();
        state_ = State::Command;
      }
      break;
  }
}

}  // namespace labelbuddy
