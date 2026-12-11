# Third-party components

SondeDeck includes or depends on a small number of third-party components.

This file is a practical summary only. The licence files bundled with each component are the authoritative licence terms.

## Vendored components

### rs1729_rs41_fec

Path:

```text
lib/rs1729_rs41_fec/
```

Purpose:

- RS41 FEC/BCH support
- Wrapper around upstream RS41 FEC code

Licence information:

```text
lib/rs1729_rs41_fec/LICENSE
lib/rs1729_rs41_fec/src/README.md
```

The RS41 FEC component is GPL-licensed. SondeDeck is therefore distributed under **GPL-3.0-or-later**.

### TFT_eSPI

Path:

```text
lib/TFT_eSPI/
```

Purpose:

- ST7789 display support
- TFT drawing primitives
- Text and simple UI rendering

Licence information:

```text
lib/TFT_eSPI/license.txt
```

The vendored copy is trimmed to what this board uses: the ST7789 driver, the ESP32-S3 processor support and the GLCD font. Tools, examples, other display drivers and the `User_Setups` folder were removed. The display configuration is passed as build flags in `platformio.ini` instead of a user setup file.

### TinyGPSPlus

Path:

```text
lib/TinyGPSPlus/
```

Purpose:

- Parsing local GPS NMEA data from the T-Deck Plus GPS module

Copyright (C) 2008-2013 Mikal Hart. Licensed under the GNU Lesser General Public License v2.1 or later (as stated in the source headers).

Licence text:

```text
lib/TinyGPSPlus/LICENSE
```

## PlatformIO dependencies

### Semtech SX126x driver

Purpose:

- SX1262 low-level radio driver

This dependency is pulled by PlatformIO during build and is not committed under `lib/` in the SondeDeck source tree.

Licence information is provided by the dependency package pulled by PlatformIO.

`src/radio/sx126x_long_rx.cpp` is a reduced copy of Semtech's long-packet example code (Revised BSD licence, copyright Semtech Corporation 2019).

### SensorLib

Purpose:

- GT911 touch controller driver

Pulled by PlatformIO from `lib_deps`, pinned to `lewisxhe/SensorLib@0.4.1`. MIT licence, copyright Lewis He.

## External services

### SondeHub

SondeDeck can query SondeHub predictions in read-only mode by sonde serial.

The handheld does not upload telemetry, listener position, chase-car position, or recovery reports.

SondeDeck is not affiliated with or endorsed by SondeHub.
