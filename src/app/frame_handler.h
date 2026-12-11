#pragma once

namespace app {
// Decodes the frame the receiver is holding, updates everything that depends
// on it, then lets the receiver hunt for the next one.
void handleCapturedFrame();
}
