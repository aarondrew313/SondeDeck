# Changelog

## v2.0

A rewrite of the source tree with no new radio or decoding features. On the device everything looks and behaves as in v1.3, except for the items under "Behaviour changes" and "Branding and dashboard".

**Not source-compatible with v1.x.** Files were split, moved and renamed, and `main.cpp` now only calls `app::setup()` / `app::loop()`. Patches or files from v1.x will not apply directly; port changes into the matching module listed under "Code layout". Saved device settings (Wi-Fi, country, frequency mode and manual frequency) are kept in the same flash keys, so upgrading a device needs no reconfiguration.

### Branding and dashboard
- The splash, web mode and About screens now show "SondeDeck" (the old `SPLASH_NAME` constant, which said "SondeHub", is gone; `APP_NAME` is used everywhere).
- The web dashboard is restyled to match the a-net.dev site: the same dark greys, `#00ff66` green, Bootstrap-style cards, buttons and form fields, and a footer linking to the project page and GitHub. Element IDs, API calls and behaviour are unchanged.

### Build
- Fixed two spots that the ESP32 toolchain (C++11) rejects: brace-assigning structs that have default member values (`frame_handler.cpp`, `home_page.cpp`).

- Touch input now uses SensorLib's current `TouchDrv.hpp` / `getTouchPoints()` API, which removes the two deprecation warnings from SensorLib 0.4.1. Behaviour is unchanged.

### Dependencies
- SensorLib is pinned to `0.4.1` instead of tracking the latest release.
- The TinyGPSPlus LGPL-2.1 licence text is included at `lib/TinyGPSPlus/LICENSE`.

### Libraries
- TFT_eSPI is trimmed from 3.6 MB to about 0.5 MB. Only the ST7789 driver, the ESP32-S3 support and the GLCD font are kept.
- The TFT_eSPI setup now lives in `platformio.ini` build flags, so editing `User_Setup` files is no longer needed.
- Removed `keywords.txt` and other IDE-only files.
- Fixed the board name typo in `boards/T-Deck.json`.

### Code layout
- `main.cpp` (1,700 lines) is split into `src/app/`, with one module per concern: input, key commands, web mode, frame handling, screen refresh, tuning, backlight, the Wi-Fi text editor and serial output.
- `ui/display.cpp` (2,000 lines) is split into:
  - drawing helpers (`ui/draw.*`);
  - screen geometry (`ui/layout.h`), shared with touch hit-testing;
  - the page list (`ui/page.h`);
  - one file per screen in `ui/pages/`.
- The web dashboard is split into four parts: the server, the status JSON builder, the HTML page and a small JSON writer.
- The top-bar codes, Home tile dots and web pills now come from one function (`models/status_indicators.*`).
- Removed five copies of the string-copy helper and three copies of the haversine/bearing maths (now `util/text.h` and `navigation/geo_math.*`).
- Removed unused fields, methods and decoder states.
- Renamed things to match what they do:
  - `chase_math` → `recovery_navigation`
  - `SondeWifi` → `WifiConnection`
  - `PowerSettings` → `BacklightSettings`
  - `OnlinePredictionClient` → `SondeHubPredictionClient`
  - pages `Navigation` → `Recovery`, `Power` → `Settings`, `HelpStatus` → `HelpIcons`
- All configuration is in `src/config/`.
- Total source size went from 9,200 to 7,000 lines. The largest file is now under 400 lines.

### Behaviour changes
- **Reject screen.** The "Decode rejected" screen now draws its top-bar line, battery icon and Web/Home/Info buttons. Previously they were missing.
- **Web dashboard status.**
  - The pills now use the same rules as the device's top bar.
    - Example: after 10 s without frames, the sonde pill shows `S?` like the device, instead of `S+`.
  - The JSON gains a `status_level` object, which the page uses to colour the pills.
- **Web mode text.** The web mode screen says "Web dashboard active" instead of "Read-only dashboard active", because the dashboard has controls.
- **User agent.** The SondeHub request now sends `SondeDeck/v2.0` (was the stale `SondeDeck/0.7`).
