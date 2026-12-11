#pragma once

#include "../decoder/rs41_decoder.h"

namespace app {
void printStartupBanner();
// One line per frame by default; see DebugConfig for the detailed report.
void printFrameReport();
void printDecodeReject(const Rs41DecodeResult& result);
void printPredictionUpdate();
}
