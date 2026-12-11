#include "battery_monitor.h"

#include <Arduino.h>
#include <math.h>

#include "../config/board_pins.h"

namespace {
struct CurvePoint {
    float voltage;
    int percent;
};

// Typical single-cell Li-ion discharge curve under light load.
constexpr CurvePoint DISCHARGE_CURVE[] = {
    {4.20f, 100}, {4.10f, 90}, {4.00f, 80}, {3.92f, 70},
    {3.85f, 60},  {3.79f, 50}, {3.73f, 40}, {3.68f, 30},
    {3.61f, 20},  {3.50f, 10}, {3.30f, 0},
};
constexpr size_t CURVE_POINTS = sizeof(DISCHARGE_CURVE) / sizeof(DISCHARGE_CURVE[0]);

// There is no charger status pin, so a near-full reading suggests USB power.
constexpr float EXTERNAL_POWER_VOLTS = 4.18f;

bool hasSmoothedValue = false;
float smoothedVoltage = 0.0f;

float readBatteryVoltage() {
    constexpr uint8_t samples = 8;
    uint32_t totalMv = 0;

    for (uint8_t i = 0; i < samples; ++i) {
        totalMv += analogReadMilliVolts(BoardPins::BATTERY_ADC);
        delayMicroseconds(250);
    }

    // The ADC sees the cell through a 1:2 divider.
    const float adcMv = static_cast<float>(totalMv) / samples;
    return (adcMv * 2.0f) / 1000.0f;
}

int percentFromVoltage(float voltage) {
    if (!isfinite(voltage) || voltage < 2.5f) {
        return -1;
    }

    if (voltage >= DISCHARGE_CURVE[0].voltage) {
        return 100;
    }

    for (size_t i = 0; i + 1 < CURVE_POINTS; ++i) {
        const CurvePoint high = DISCHARGE_CURVE[i];
        const CurvePoint low = DISCHARGE_CURVE[i + 1];

        if (voltage <= high.voltage && voltage >= low.voltage) {
            const float position = (voltage - low.voltage) / (high.voltage - low.voltage);
            return low.percent +
                   static_cast<int>((high.percent - low.percent) * position + 0.5f);
        }
    }

    return 0;
}
}

void BatteryMonitor::begin() {
    pinMode(BoardPins::BATTERY_ADC, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(BoardPins::BATTERY_ADC, ADC_11db);
}

BatteryState BatteryMonitor::read() {
    const float voltage = readBatteryVoltage();

    if (!hasSmoothedValue) {
        smoothedVoltage = voltage;
        hasSmoothedValue = true;
    } else {
        smoothedVoltage = smoothedVoltage * 0.85f + voltage * 0.15f;
    }

    BatteryState state;
    state.voltage = smoothedVoltage;
    state.percent = percentFromVoltage(smoothedVoltage);
    state.externalPowerLikely =
        isfinite(smoothedVoltage) && smoothedVoltage >= EXTERNAL_POWER_VOLTS;
    return state;
}
