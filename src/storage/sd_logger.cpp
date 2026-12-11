#include "sd_logger.h"

#include <SD.h>
#include <SPI.h>
#include <ctype.h>

#include "../config/board_pins.h"
#include "../util/text.h"

namespace {
constexpr const char* LOG_DIR = "/logs";
constexpr const char* SONDES_DIR = "/logs/sondes";
constexpr const char* INDEX_PATH = "/logs/index.csv";
constexpr const char* LATEST_PATH = "/logs/latest.csv";
constexpr const char* LAST_SEEN_PATH = "/logs/last_seen.txt";

constexpr const char* TRACK_HEADER =
    "timestamp_ms,serial,frame,rssi_dbm,"
    "sonde_gps_valid,sonde_lat,sonde_lon,sonde_alt_m,"
    "sonde_hspeed_mps,sonde_vspeed_mps,sonde_heading_deg,sonde_sats,pdop,"
    "gps_week,gps_tow_ms,"
    "local_fix,local_lat,local_lon,local_alt_m,local_sats,"
    "range_m,bearing_deg,elevation_deg,straight_line_m,relative_alt_m,"
    "battery_percent,battery_voltage";

constexpr const char* INDEX_HEADER = "timestamp_ms,event,serial,track_path,summary_path";

// Keeps only characters that are safe in a directory name.
void serialForPath(const char* input, char* output, size_t length) {
    size_t written = 0;
    for (const char* p = input != nullptr ? input : ""; *p != '\0' && written + 1 < length; ++p) {
        const unsigned char c = static_cast<unsigned char>(*p);
        if (isalnum(c) || c == '-' || c == '_') {
            output[written++] = static_cast<char>(c);
        }
    }
    output[written] = '\0';

    if (written == 0) {
        copyText(output, length, "UNKNOWN");
    }
}

// ---- CSV and key=value helpers ----

void csvText(File& file, const char* value) {
    file.print('"');
    for (const char* p = value; *p != '\0'; ++p) {
        if (*p == '"') {
            file.print("\"\"");
        } else {
            file.print(*p);
        }
    }
    file.print('"');
}

template <typename T>
void csvValue(File& file, T value) {
    file.print(',');
    file.print(value);
}

// Unknown values are left as empty CSV cells.
void csvNumber(File& file, double value, uint8_t decimals) {
    file.print(',');
    if (isfinite(value)) {
        file.print(value, decimals);
    }
}

template <typename T>
void keyValue(File& file, const char* key, T value) {
    file.print(key);
    file.print('=');
    file.println(value);
}

void keyValue(File& file, const char* key, double value, uint8_t decimals) {
    file.print(key);
    file.print('=');
    file.println(value, decimals);
}

bool fileIsEmpty(const char* path) {
    if (!SD.exists(path)) {
        return true;
    }
    File existing = SD.open(path, FILE_READ);
    if (!existing) {
        return false;
    }
    const bool empty = existing.size() == 0;
    existing.close();
    return empty;
}
}

bool SdLogger::begin() {
    for (int pin : {BoardPins::SD_CS, BoardPins::DISPLAY_CS, BoardPins::RADIO_NSS}) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, HIGH);
    }
    SPI.begin(BoardPins::SPI_SCK, BoardPins::SPI_MISO, BoardPins::SPI_MOSI);

    available_ = SD.begin(BoardPins::SD_CS, SPI, 25000000);
    if (!ensureReady()) {
        enabled_ = false;
        return false;
    }

    enabled_ = true;
    lastWriteOk_ = true;
    lastError_[0] = '\0';
    return true;
}

bool SdLogger::toggleEnabled() {
    if (!ensureReady()) {
        enabled_ = false;
        return false;
    }

    enabled_ = !enabled_;
    if (enabled_) {
        lastError_[0] = '\0';
    }
    return enabled_;
}

void SdLogger::resetSessionCounter() {
    framesLogged_ = 0;
    activeSondeFrames_ = 0;
}

LoggerStatus SdLogger::status() const {
    LoggerStatus s;
    s.available = available_;
    s.enabled = enabled_;
    s.lastWriteOk = lastWriteOk_;
    s.framesLogged = framesLogged_;
    copyText(s.activeSerial, activeSerial_);
    copyText(s.activePath, activePath_);
    copyText(s.lastError, lastError_);
    return s;
}

bool SdLogger::logFrame(const SondeState& sonde, const NavigationInfo& navigation,
                        const BatteryState& battery, uint32_t timestampMs) {
    if (!enabled_ || !ensureReady()) {
        return false;
    }

    char serial[12];
    serialForPath(sonde.telemetry.serial, serial, sizeof(serial));

    char sondeDir[40];
    snprintf(sondeDir, sizeof(sondeDir), "%s/%s", SONDES_DIR, serial);
    if (!SD.exists(sondeDir) && !SD.mkdir(sondeDir)) {
        return fail("Could not create sonde dir");
    }

    char trackPath[64];
    char summaryPath[64];
    snprintf(trackPath, sizeof(trackPath), "%s/track.csv", sondeDir);
    snprintf(summaryPath, sizeof(summaryPath), "%s/summary.txt", sondeDir);

    if (strcmp(serial, activeSerial_) != 0) {
        copyText(activeSerial_, serial);
        copyText(activePath_, trackPath);
        activeSondeFirstSeenMs_ = timestampMs;
        activeSondeFrames_ = 0;
        appendIndexEntry(serial, trackPath, summaryPath, timestampMs);
    }

    const Frame frame{serial, sonde, navigation, battery, timestampMs};

    // Attempt every file even if one fails, so a single bad file does not
    // stop the others being updated.
    bool ok = appendTrackRow(trackPath, frame);
    ok = appendTrackRow(LATEST_PATH, frame) && ok;
    ok = writeSummary(summaryPath, frame) && ok;
    ok = writeLastSeen(frame) && ok;

    lastWriteOk_ = ok;
    if (ok) {
        ++framesLogged_;
        ++activeSondeFrames_;
        lastError_[0] = '\0';
    }
    return ok;
}

bool SdLogger::ensureReady() {
    if (!available_) {
        return fail("No SD card");
    }
    if (!directoriesReady_) {
        directoriesReady_ = createBaseDirectories();
    }
    if (!directoriesReady_) {
        return fail("Could not create log dirs");
    }
    return true;
}

bool SdLogger::createBaseDirectories() {
    if ((!SD.exists(LOG_DIR) && !SD.mkdir(LOG_DIR)) ||
        (!SD.exists(SONDES_DIR) && !SD.mkdir(SONDES_DIR))) {
        return false;
    }

    if (!SD.exists(INDEX_PATH)) {
        File file = SD.open(INDEX_PATH, FILE_APPEND);
        if (!file) {
            return false;
        }
        file.println(INDEX_HEADER);
        file.close();
    }
    return true;
}

bool SdLogger::appendTrackRow(const char* path, const Frame& frame) {
    if (fileIsEmpty(path)) {
        File header = SD.open(path, FILE_APPEND);
        if (!header) {
            return fail("Could not write CSV header");
        }
        header.println(TRACK_HEADER);
        header.close();
    }

    File file = SD.open(path, FILE_APPEND);
    if (!file) {
        return fail("Could not append track");
    }

    const SondeTelemetry& t = frame.sonde.telemetry;
    const NavigationInfo& nav = frame.navigation;

    file.print(frame.timestampMs);
    file.print(',');
    csvText(file, frame.serial);
    csvValue(file, t.frameNumber);
    csvValue(file, t.rssiDbm);
    csvValue(file, frame.sonde.gpsUsable ? 1 : 0);
    csvNumber(file, t.latitude, 6);
    csvNumber(file, t.longitude, 6);
    csvNumber(file, t.altitudeMetres, 2);
    csvNumber(file, t.horizontalSpeedMps, 2);
    csvNumber(file, t.verticalSpeedMps, 2);
    csvNumber(file, t.headingDegrees, 1);
    csvValue(file, t.satellites);
    csvNumber(file, t.positionDop, 1);
    csvValue(file, t.gpsWeek);
    csvValue(file, t.gpsTowMs);
    csvValue(file, nav.localFixValid ? 1 : 0);
    csvNumber(file, nav.localLatitude, 6);
    csvNumber(file, nav.localLongitude, 6);
    csvNumber(file, nav.localAltitudeMetres, 2);
    csvValue(file, nav.localSatellites);
    csvNumber(file, nav.distanceMetres, 1);
    csvNumber(file, nav.bearingDegrees, 1);
    csvNumber(file, nav.elevationDegrees, 1);
    csvNumber(file, nav.straightLineMetres, 1);
    csvNumber(file, nav.relativeAltitudeMetres, 1);
    csvValue(file, frame.battery.percent);
    csvNumber(file, frame.battery.voltage, 3);
    file.println();

    file.close();
    return true;
}

bool SdLogger::writeSummary(const char* path, const Frame& frame) {
    SD.remove(path);
    File file = SD.open(path, FILE_WRITE);
    if (!file) {
        return fail("Could not write summary");
    }

    const SondeTelemetry& t = frame.sonde.telemetry;
    const NavigationInfo& nav = frame.navigation;

    file.println("SondeDeck sonde summary");
    file.println();
    keyValue(file, "serial", frame.serial);
    keyValue(file, "first_seen_ms", activeSondeFirstSeenMs_);
    keyValue(file, "last_seen_ms", frame.timestampMs);
    keyValue(file, "frames_this_session", activeSondeFrames_ + 1);
    keyValue(file, "last_frame", t.frameNumber);
    keyValue(file, "last_rssi_dbm", t.rssiDbm);
    keyValue(file, "sonde_gps_valid", frame.sonde.gpsUsable ? 1 : 0);
    keyValue(file, "sonde_lat", t.latitude, 6);
    keyValue(file, "sonde_lon", t.longitude, 6);
    keyValue(file, "sonde_alt_m", t.altitudeMetres, 2);
    keyValue(file, "sonde_hspeed_mps", t.horizontalSpeedMps, 2);
    keyValue(file, "sonde_vspeed_mps", t.verticalSpeedMps, 2);
    keyValue(file, "sonde_heading_deg", t.headingDegrees, 1);
    keyValue(file, "sonde_sats", t.satellites);
    keyValue(file, "local_gps_valid", nav.localFixValid ? 1 : 0);
    keyValue(file, "local_lat", nav.localLatitude, 6);
    keyValue(file, "local_lon", nav.localLongitude, 6);
    keyValue(file, "range_m", nav.distanceMetres, 1);
    keyValue(file, "bearing_deg", nav.bearingDegrees, 1);
    keyValue(file, "elevation_deg", nav.elevationDegrees, 1);
    keyValue(file, "battery_percent", frame.battery.percent);
    keyValue(file, "battery_voltage", static_cast<double>(frame.battery.voltage), 3);

    file.close();
    return true;
}

bool SdLogger::writeLastSeen(const Frame& frame) {
    SD.remove(LAST_SEEN_PATH);
    File file = SD.open(LAST_SEEN_PATH, FILE_WRITE);
    if (!file) {
        return fail("Could not write last seen");
    }

    const SondeTelemetry& t = frame.sonde.telemetry;
    const NavigationInfo& nav = frame.navigation;

    file.println("SondeDeck last seen");
    file.println();
    keyValue(file, "timestamp_ms", frame.timestampMs);
    keyValue(file, "serial", frame.serial);
    keyValue(file, "frame", t.frameNumber);
    keyValue(file, "rssi_dbm", t.rssiDbm);
    keyValue(file, "sonde_gps_valid", frame.sonde.gpsUsable ? 1 : 0);
    keyValue(file, "sonde_lat", t.latitude, 6);
    keyValue(file, "sonde_lon", t.longitude, 6);
    keyValue(file, "sonde_alt_m", t.altitudeMetres, 2);
    keyValue(file, "local_gps_valid", nav.localFixValid ? 1 : 0);
    keyValue(file, "local_lat", nav.localLatitude, 6);
    keyValue(file, "local_lon", nav.localLongitude, 6);
    keyValue(file, "range_m", nav.distanceMetres, 1);
    keyValue(file, "bearing_deg", nav.bearingDegrees, 1);
    keyValue(file, "elevation_deg", nav.elevationDegrees, 1);
    keyValue(file, "battery_percent", frame.battery.percent);

    file.close();
    return true;
}

void SdLogger::appendIndexEntry(const char* serial, const char* trackPath, const char* summaryPath,
                                uint32_t timestampMs) {
    File file = SD.open(INDEX_PATH, FILE_APPEND);
    if (!file) {
        fail("Could not append index");
        return;
    }

    file.print(timestampMs);
    file.print(',');
    csvText(file, "seen");
    file.print(',');
    csvText(file, serial);
    file.print(',');
    csvText(file, trackPath);
    file.print(',');
    csvText(file, summaryPath);
    file.println();
    file.close();
}

bool SdLogger::fail(const char* message) {
    copyText(lastError_, message);
    lastWriteOk_ = false;
    return false;
}
