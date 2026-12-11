#include "tuning.h"

#include "app_state.h"
#include "devices.h"
#include "screen_refresh.h"

namespace app {

void tuneTo(uint32_t frequencyHz) {
    if (!receiver.setFrequencyHz(frequencyHz)) {
        Serial.printf("Frequency change failed: %.3f MHz\n", frequencyHz / 1000000.0);
        return;
    }

    frequencyManager.noteTuned(millis());
    const FrequencyStatus status = frequencyManager.status(millis());
    Serial.printf("Frequency selected: %.3f MHz  %s %s %s\n", frequencyHz / 1000000.0, status.country,
                  status.siteName, status.siteCode);
}

void applyFrequencyChange(uint32_t frequencyHz) {
    tuneTo(frequencyHz);
    if (!state.webMode) {
        forceDisplayRefresh();
    }
}

void updateScan() {
    const uint32_t now = millis();
    if (frequencyManager.shouldAdvanceScan(receiver.isSearching(), now)) {
        tuneTo(frequencyManager.advanceScan(now));
    }
}

}
