#pragma once

// Serial log switches. The defaults give one summary line per decoded frame.
namespace DebugConfig {
constexpr bool LOG_FRAME_SUMMARY = true;
constexpr bool LOG_FRAME_DETAIL = false;
constexpr bool LOG_DECODE_REJECTS = false;
constexpr bool LOG_PREDICTION_UPDATES = false;
}
