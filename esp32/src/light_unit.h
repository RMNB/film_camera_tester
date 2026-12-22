/*

    Header file for describing supported Light Units

    Sensor detection is based on a resistive button array approach

    Hardware:
    Common resistor 2.2K plus 10K pullup resistor (Nano analog inputs A6/A7
   don't have internal pullups). When device not connected, analog input should
   read 1024

    Light Units
    0 - no resistor, shorted, not in use
    1 - Light Unit #1   366  1K    - LU V1 On/Off, PWM not guaranteed
    2 - Light Unit #2   535  2K    -
    3 - Light Unit #3   635  3K    -

    Copyright (C) 2021  Serhiy Rozum


*/
#pragma once

#ifndef _LIGHT_UNIT_H
#define _LIGHT_UNIT_H

#include "config.h"
#include "device.h"
#include "selection_items.h"
#include <Arduino.h>

// ============================================================================
// Light Unit Hardware Devices
// ============================================================================
// Sensor detection is based on the resistive divider on the Light Unit port.
// When device is disconnected, the analog pin reads open circuit (3.3V).
// Light Units:
//   0 - No resistor / shorted (not in use)
//   1 - Light Unit #1 (1.0k)
//   2 - Light Unit #2 (2.0k resistor -> ADC ~2511 on ESP32)
//   3 - Light Unit #3 (3.0k)
//
// NOTE (ESP32 PWM Calibration):
// On ESP32, hardware PWM is driven by the LEDC peripheral on GPIO 4 (13-bit).
// These active and factory default calibration tables (frequency, duty cycle, bits)
// for K=12.50 and K=14.03 apply EXCLUSIVELY to Light Unit #2 (calibrated PWM unit):
//   -> src/settings.h (DefaultK12LEDC & DefaultK14LEDC)
// and stored in NVRAM under "k12_ledc" and "k14_ledc".
// Light Unit #1 is an uncalibrated digital On/Off unit and does not use these tables.
// ============================================================================

class LightUnit : public Device {
public:
  LightUnit(DeviceID id, int adc_value) : Device(id, adc_value) {};
};

LightUnit LightUnit2 = {DeviceID::LIGHT_UNIT_2, 2511}; // 2.0k ID resistor

#endif
