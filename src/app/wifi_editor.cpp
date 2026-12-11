#include "wifi_editor.h"

#include <ctype.h>

#include "../util/text.h"
#include "app_state.h"
#include "devices.h"
#include "input_router.h"
#include "page_navigation.h"
#include "screen_refresh.h"

namespace {
char numberLayerChar(char key) {
    if (isdigit(static_cast<unsigned char>(key))) {
        return key;
    }

    switch (toupper(static_cast<unsigned char>(key))) {
        case 'W': return '1';
        case 'E': return '2';
        case 'R': return '3';
        case 'S': return '4';
        case 'D': return '5';
        case 'F': return '6';
        case 'Z': return '7';
        case 'X': return '8';
        case 'C': return '9';
        case 'Q':
        case 'P': return '0';  // the keyboard's own 0 key does not report
        default:  return 0;
    }
}

char symbolLayerChar(char key) {
    // Symbols typed directly pass straight through.
    if (strchr("#()-'\"@*/_;:?!,$", key) != nullptr && key != '\0') {
        return key;
    }

    switch (toupper(static_cast<unsigned char>(key))) {
        case 'Q': return '#';
        case 'T': return '(';
        case 'Y': return ')';
        case 'U': return '-';
        case 'I': return '\'';
        case 'O': return '"';
        case 'P': return '@';
        case 'A': return '*';
        case 'G': return '/';
        case 'H': return '_';
        case 'J': return ';';
        case 'K': return ':';
        case 'V': return '?';
        case 'B': return '!';
        case 'N': return ',';
        case 'M': return '$';
        default:  return 0;
    }
}
}

void WifiTextEditor::begin(Field field, const char* initialText) {
    field_ = field;
    layer_ = Layer::Letters;
    copyText(text_, initialText);
}

void WifiTextEditor::end() {
    field_ = Field::None;
    layer_ = Layer::Letters;
    text_[0] = '\0';
}

const char* WifiTextEditor::fieldName() const {
    switch (field_) {
        case Field::Ssid:     return "SSID";
        case Field::Password: return "Password";
        case Field::None:     break;
    }
    return "";
}

const char* WifiTextEditor::modeName() const {
    switch (layer_) {
        case Layer::Numbers: return "123";
        case Layer::Symbols: return "SYM";
        case Layer::Letters: break;
    }
    return "ABC";
}

bool WifiTextEditor::append(char c) {
    const size_t length = strlen(text_);
    if (c == 0 || length >= sizeof(text_) - 1) {
        return false;
    }
    text_[length] = c;
    text_[length + 1] = '\0';
    return true;
}

WifiTextEditor::KeyResult WifiTextEditor::handleKey(char key) {
    if (!active()) {
        return KeyResult::Ignored;
    }

    if (key == '\r' || key == '\n') {
        return KeyResult::Save;
    }

    if (key == ' ') {
        layer_ = static_cast<Layer>((static_cast<uint8_t>(layer_) + 1) % 3);
        return KeyResult::Changed;
    }

    if (key == 8 || key == 127) {  // backspace / delete
        const size_t length = strlen(text_);
        if (length == 0) {
            return KeyResult::Ignored;
        }
        text_[length - 1] = '\0';
        return KeyResult::Changed;
    }

    char c = 0;
    switch (layer_) {
        case Layer::Numbers: c = numberLayerChar(key); break;
        case Layer::Symbols: c = symbolLayerChar(key); break;
        case Layer::Letters: c = (key >= 32 && key <= 126) ? key : 0; break;
    }
    return append(c) ? KeyResult::Changed : KeyResult::Ignored;
}

namespace app {

WifiTextEditor wifiEditor;

namespace {
// Leaving or entering the editor changes the Online page layout, so start
// from a blank screen.
void redrawFromBlank() {
    resetKeyRepeat();
    display.resetScreen();
    forceDisplayRefresh();
}
}

void beginWifiEdit(WifiTextEditor::Field field) {
    closeHelp();
    state.page = DisplayPage::Online;
    wifiEditor.begin(field, field == WifiTextEditor::Field::Ssid ? wifi.ssid() : wifi.password());
    redrawFromBlank();
}

void saveWifiEdit() {
    if (wifiEditor.field() == WifiTextEditor::Field::Ssid) {
        wifi.setCredentials(wifiEditor.text(), wifi.password());
    } else if (wifiEditor.field() == WifiTextEditor::Field::Password) {
        wifi.setCredentials(wifi.ssid(), wifiEditor.text());
    }
    wifiEditor.end();
    redrawFromBlank();
}

void handleWifiEditKey(char key) {
    switch (wifiEditor.handleKey(key)) {
        case WifiTextEditor::KeyResult::Save:    saveWifiEdit(); break;
        case WifiTextEditor::KeyResult::Changed: forceDisplayRefresh(); break;
        case WifiTextEditor::KeyResult::Ignored: break;
    }
}

}
