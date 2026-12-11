#include "display.h"

#include "../config/board_pins.h"
#include "../models/status_indicators.h"
#include "draw.h"
#include "pages/pages.h"

namespace {
constexpr uint8_t BACKLIGHT_PWM_CHANNEL = 0;
constexpr uint32_t BACKLIGHT_PWM_FREQ = 5000;
constexpr uint8_t BACKLIGHT_PWM_BITS = 8;

void writeBacklight(uint8_t percent) {
    ledcWrite(BACKLIGHT_PWM_CHANNEL, static_cast<uint8_t>((255U * percent) / 100U));
}

void drawPageBody(DisplayPage page, const PageContext& context) {
    switch (page) {
        case DisplayPage::Home:      drawHomePage(context); break;
        case DisplayPage::Overview:  drawOverviewPage(context); break;
        case DisplayPage::Sonde:     drawSondePage(context); break;
        case DisplayPage::Recovery:  drawRecoveryPage(context); break;
        case DisplayPage::LocalGps:  drawLocalGpsPage(context); break;
        case DisplayPage::Logging:   drawLoggingPage(context); break;
        case DisplayPage::Settings:  drawSettingsPage(context); break;
        case DisplayPage::Frequency: drawFrequencyPage(context); break;
        case DisplayPage::Online:    drawOnlinePage(context); break;
        case DisplayPage::Help:      drawHelpPage(); break;
        case DisplayPage::HelpIcons: drawHelpIconsPage(); break;
        case DisplayPage::About:     drawAboutPage(); break;
    }
}
}

bool SondeDisplay::begin() {
    pinMode(BoardPins::POWER_ENABLE, OUTPUT);
    digitalWrite(BoardPins::POWER_ENABLE, HIGH);
    delay(150);

    // Deselect the other SPI devices before the display starts talking.
    for (int pin : {BoardPins::DISPLAY_CS, BoardPins::SD_CS, BoardPins::RADIO_NSS}) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, HIGH);
    }

    pinMode(BoardPins::DISPLAY_BACKLIGHT, OUTPUT);
    ledcSetup(BACKLIGHT_PWM_CHANNEL, BACKLIGHT_PWM_FREQ, BACKLIGHT_PWM_BITS);
    ledcAttachPin(BoardPins::DISPLAY_BACKLIGHT, BACKLIGHT_PWM_CHANNEL);
    writeBacklight(75);

    Draw::tft().init();
    Draw::tft().setRotation(1);
    Draw::clearScreen();

    ready_ = true;
    screen_ = Screen::None;
    return true;
}

void SondeDisplay::setBrightnessPercent(uint8_t percent) {
    if (percent > 100) {
        percent = 100;
    }
    // Written twice: a single write after a quick B-key step does not always
    // take effect on the panel.
    writeBacklight(percent);
    delay(1);
    writeBacklight(percent);
}

void SondeDisplay::resetScreen() {
    if (!ready_) {
        return;
    }

    screen_ = Screen::None;
    page_ = DisplayPage::Home;
    overviewLayout_ = OverviewLayout::Unknown;
    Draw::setFullRedraw(true);
    Draw::forgetCachedText();

    TFT_eSPI& tft = Draw::tft();
    tft.resetViewport();
    tft.setAddrWindow(0, 0, ::Screen::WIDTH, ::Screen::HEIGHT);
    tft.fillScreen(Colour::BLACK);
    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(1);
    tft.setTextSize(1);
    tft.setTextPadding(0);
    tft.setTextWrap(false, false);
}

void SondeDisplay::showSplash(bool promptVisible) {
    if (!ready_) {
        return;
    }

    if (screen_ != Screen::Splash) {
        Draw::clearScreen();
        drawSplashBackground();
        screen_ = Screen::Splash;
    }
    drawSplashPrompt(promptVisible);
}

void SondeDisplay::showPage(DisplayPage page, const SondeState& sonde, const NavigationInfo& navigation,
                            const AppStatus& status, uint8_t homeSelection) {
    if (!ready_) {
        return;
    }

    if (page == DisplayPage::Overview) {
        const OverviewLayout layout = !sonde.heard     ? OverviewLayout::WaitingForSonde
                                      : sonde.gpsUsable ? OverviewLayout::SondeGps
                                                        : OverviewLayout::SondeNoGps;
        if (layout != overviewLayout_) {
            screen_ = Screen::None;
            overviewLayout_ = layout;
        }
    }

    const bool fullRedraw = screen_ != Screen::Page || page_ != page;
    Draw::setFullRedraw(fullRedraw);
    if (fullRedraw) {
        Draw::clearScreen();
        screen_ = Screen::Page;
        page_ = page;
    }

    const StatusIndicators indicators = computeStatusIndicators(status);
    drawTopBar(page, status, indicators);
    drawFooter();

    drawPageBody(page, PageContext{sonde, navigation, status, indicators, homeSelection});
    Draw::setFullRedraw(false);
}

void SondeDisplay::showWebMode(const AppStatus& status, const char* ipAddress, const char* webStatus) {
    if (!ready_) {
        return;
    }

    if (screen_ != Screen::WebMode) {
        Draw::clearScreen();
        drawWebModeBackground();
        screen_ = Screen::WebMode;
        Draw::forgetCachedText();
    }
    drawWebModeStatus(status.webServerRunning, ipAddress, webStatus);
}

void SondeDisplay::showDecodeFailure(const char* reason, int8_t rssiDbm, const AppStatus& status) {
    if (!ready_) {
        return;
    }

    const bool fullRedraw = screen_ != Screen::Reject;
    Draw::setFullRedraw(fullRedraw);
    if (fullRedraw) {
        Draw::clearScreen();
        screen_ = Screen::Reject;
    }

    const StatusIndicators indicators = computeStatusIndicators(status);
    drawTopBar(DisplayPage::Overview, status, indicators);
    drawRejectBody(reason, rssiDbm);
    drawFooter();
    Draw::setFullRedraw(false);
}
