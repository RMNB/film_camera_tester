#pragma once

#ifndef _SETTINGS_H
#define _SETTINGS_H

#include <Arduino.h>
#include <Preferences.h>
#include <stdint.h>

#define LIGHT_UNIT_TABLE_SIZE 14

struct LEDCPWM {
  uint32_t freq;
  uint32_t duty;
  uint8_t bits;
};

struct LEDCTable {
  LEDCPWM stops[LIGHT_UNIT_TABLE_SIZE];
};

struct WiFiSettings {
  char ssid[33];
  char password[65];
  bool auto_connect;
};

// ============================================================================
// Factory Default LEDC PWM Calibration Tables for Light Unit #2
// ============================================================================
const LEDCTable DefaultK12LEDC = {{
    {5987, 83, 13},    // EV 4 (Hidden)
    {6000, 94, 13},    // EV 5
    {6012, 109, 13},   // EV 6
    {5968, 133, 13},   // EV 7
    {5952, 171, 13},   // EV 8
    {6004, 223, 13},   // EV 9
    {6031, 300, 13},   // EV 10
    {5948, 412, 13},   // EV 11
    {6000, 584, 13},   // EV 12
    {6000, 844, 13},   // EV 13
    {6000, 1254, 13},  // EV 14
    {6000, 1931, 13},  // EV 15
    {6000, 3200, 13},  // EV 16
    {5000, 5876, 13}   // EV 17
}};

const LEDCTable DefaultK14LEDC = {{
    {6017, 85, 13},    // EV 4 (Hidden)
    {6017, 96, 13},    // EV 5
    {6000, 112, 13},   // EV 6
    {5970, 139, 13},   // EV 7
    {5968, 179, 13},   // EV 8
    {5987, 233, 13},   // EV 9
    {5991, 315, 13},   // EV 10
    {6003, 437, 13},   // EV 11
    {6000, 620, 13},   // EV 12
    {5988, 899, 13},   // EV 13
    {6000, 1344, 13},  // EV 14
    {6000, 2088, 13},  // EV 15
    {6000, 3525, 13},  // EV 16
    {5000, 6808, 13}   // EV 17
}};

template <typename T> class Setting {
public:
  const char* key;
  T value;
  T defaultValue;

  Setting(const char* k, T defVal) : key(k), defaultValue(defVal), value(defVal) {}

  void load() {
    Preferences prefs;
    prefs.begin("fct", true);
    size_t len = prefs.getBytesLength(key);
    if (len == sizeof(T)) {
      prefs.getBytes(key, &value, sizeof(T));
    } else {
      value = defaultValue;
    }
    prefs.end();
  }

  void update(T v) {
    value = v;
    Preferences prefs;
    prefs.begin("fct", false);
    prefs.putBytes(key, &value, sizeof(T));
    prefs.end();
  }

  void reset() {
    update(defaultValue);
  }
};

template <typename T> class RuntimeSetting {
public:
  T value;
  T defaultValue;

  RuntimeSetting(T defVal) : defaultValue(defVal), value(defVal) {}

  void load() {
    value = defaultValue;
  }

  void update(T v) {
    value = v;
  }

  void reset() {
    value = defaultValue;
  }
};

namespace Settings {
Setting<byte> Mode("mode", 0);
Setting<byte> Sound("sound", 1);
Setting<byte> Speeds("speeds", 0);
Setting<byte> Series("series", 3);
Setting<byte> FrameWidth("f_width", 36);
Setting<byte> FrameHeight("f_height", 24);
Setting<byte> KValue("k_val", 0);
Setting<unsigned long> K12Exposure("k12_e", 0);
Setting<unsigned long> K14Exposure("k14_e", 0);
Setting<unsigned long> K12ShiftedExposure("k12_s_e", 0);
Setting<unsigned long> K14ShiftedExposure("k14_s_e", 0);
Setting<byte> EVShift("ev_shift", 0);
Setting<LEDCTable> K12LEDC("k12_ledc", DefaultK12LEDC);
Setting<LEDCTable> K14LEDC("k14_ledc", DefaultK14LEDC);
Setting<WiFiSettings> WiFi("wifi", {"", "", false});
Setting<byte> WiFiEnabled("wifi_en", 0);
Setting<byte> OpeningBalance("op_bal", 100);
Setting<byte> ClosingBalance("cl_bal", 100);
Setting<byte> ScrollDirection("scroll", 0);
Setting<byte> SensorType("sensor_type", 0);
Setting<byte> SimpleType("simple_type", 0);
Setting<byte> FocalMath("focal_math", 0);

RuntimeSetting<byte> FocalPWMMode(0);
RuntimeSetting<uint8_t> FocalPWMBits(13);
RuntimeSetting<uint32_t> FocalPWMFreq(5000);
RuntimeSetting<uint32_t> FocalPWMDuty(8191);

  void resetLightTables() {
    K12LEDC.reset();
    K14LEDC.reset();
  }

void initAll() {
  Mode.load();
  Sound.load();
  Speeds.load();
  Series.load();
  FrameWidth.load();
  FrameHeight.load();
  KValue.load();
  K12Exposure.load();
  K14Exposure.load();
  K12ShiftedExposure.load();
  K14ShiftedExposure.load();
  EVShift.load();
  K12LEDC.load();
  K14LEDC.load();
  WiFi.load();
  WiFiEnabled.load();
  OpeningBalance.load();
  ClosingBalance.load();
  ScrollDirection.load();
  SensorType.load();
  SimpleType.load();
  FocalMath.load();

  FocalPWMMode.load();
  FocalPWMBits.load();
  FocalPWMFreq.load();
  FocalPWMDuty.load();
}
} // namespace Settings

#endif