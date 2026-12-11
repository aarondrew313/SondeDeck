#include "status_indicators.h"

#include "../util/text.h"

namespace {
void setIndicator(Indicator& indicator, IndicatorLevel level, const char* code) {
    indicator.level = level;
    copyText(indicator.code, code);
}

// Picks one of three codes for the three levels.
void setThreeState(Indicator& indicator, bool good, bool partial,
                   const char* goodCode, const char* partialCode, const char* missingCode) {
    if (good) {
        setIndicator(indicator, IndicatorLevel::Good, goodCode);
    } else if (partial) {
        setIndicator(indicator, IndicatorLevel::Partial, partialCode);
    } else {
        setIndicator(indicator, IndicatorLevel::Missing, missingCode);
    }
}
}

bool sondeFrameLive(const AppStatus& status) {
    return status.counters.validFrames > 0 && !status.signalLost;
}

StatusIndicators computeStatusIndicators(const AppStatus& status) {
    StatusIndicators s;

    const bool localFix = status.localGps.fix;
    const bool sondeGps = status.counters.gpsFrames > 0 && !status.signalLost;
    const bool sondeHeard = status.counters.validFrames > 0;
    // Valid frames on the tuned frequency count as locked even before the
    // frequency manager latches its own lock flag.
    const bool frequencyGood = status.frequency.locked || sondeFrameLive(status);
    const bool sdHealthy = status.logger.available && status.logger.lastError[0] == '\0';

    char gpsCode[8];
    snprintf(gpsCode, sizeof(gpsCode), "G%02u", status.localGps.satellites);
    setThreeState(s.localGps, localFix, status.localGps.checksumPassed > 0, gpsCode, "G..", "G--");

    setThreeState(s.sonde, sondeGps, sondeHeard, "S+", "S?", "S--");
    setThreeState(s.recovery, localFix && sondeGps, localFix || sondeGps, "R+", "R?", "R--");
    setThreeState(s.logging, status.logger.enabled, sdHealthy, "LOG", "SD", "SD!");
    setThreeState(s.frequency, frequencyGood, status.frequency.scanEnabled, "LCK", "SCN", "F--");
    setThreeState(s.online, status.network.connected, status.network.configured, "ONL", "W..", "W--");

    const bool allGood = localFix && sondeGps && frequencyGood;
    s.overview = allGood ? IndicatorLevel::Good : IndicatorLevel::Partial;
    return s;
}

const char* indicatorLevelName(IndicatorLevel level) {
    switch (level) {
        case IndicatorLevel::Good:    return "ok";
        case IndicatorLevel::Partial: return "warn";
        case IndicatorLevel::Missing: return "bad";
        case IndicatorLevel::None:    break;
    }
    return "none";
}
