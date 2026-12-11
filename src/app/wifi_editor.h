#pragma once

#include <Arduino.h>

// On-device text entry for the Wi-Fi SSID and password.
//
// The T-Deck keyboard has no usable number row, so Space cycles three layers:
//   ABC  keys as typed
//   123  W E R / S D F / Z X C give 1-9, Q or P gives 0
//   SYM  the symbols printed on the keys
class WifiTextEditor {
public:
    enum class Field { None, Ssid, Password };
    enum class KeyResult { Ignored, Changed, Save };

    void begin(Field field, const char* initialText);
    void end();

    bool active() const { return field_ != Field::None; }
    Field field() const { return field_; }
    KeyResult handleKey(char key);

    const char* text() const { return text_; }
    const char* fieldName() const;
    const char* modeName() const;

private:
    enum class Layer : uint8_t { Letters, Numbers, Symbols };

    bool append(char c);

    Field field_ = Field::None;
    Layer layer_ = Layer::Letters;
    char text_[65] = "";
};

namespace app {
extern WifiTextEditor wifiEditor;

void beginWifiEdit(WifiTextEditor::Field field);
void handleWifiEditKey(char key);
void saveWifiEdit();
}
