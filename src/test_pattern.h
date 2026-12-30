#pragma once

#include <stdint.h>

#include <vector>

#include "ql_protocol.h"

// Builds a 1-bpp TSPL bitmap (white = 1 bits, black = 0 bits) in the exact
// layout that is sent to the CT221B: widthBytes = target.printWidthMm, rows =
// target.labelHeightMm * 8. Used by the web UI's "Testdruck" button.
void buildTestPattern(const labelbuddy::TargetConfig& target, std::vector<uint8_t>& bitmap);
