/*

    Auto Exposure Result
    - print EV error and Speed

    Copyright (C) 2022  Serhiy Rozum

*/
#pragma once

#ifndef _RESULT_EXPOSURE_H
#define _RESULT_EXPOSURE_H

#include <Arduino.h>

#define EXPOSURE_COUNTS_MIN                                                    \
  0 // Minimum counts to display, 2.5 stops below calibrated value
#define EXPOSURE_COUNTS_MAX                                                    \
  1000000 // Maxumim counts to display, 2.5 stops above calibrated value

class ResultExposure : public Result {

public:
  ResultExposure(byte num_of_tests) : Result(num_of_tests) {};

  float captured_counts = 0;
  float captured_time = 0;
  float light_setting = 0;

  void add_test(float counts, float time, float ev_setting) {
    captured_counts = counts;
    captured_time = time;
    light_setting = ev_setting;
    Result::add_test(); // also calls invalidate_lcd()
  }

  void reset() override {
    Result::reset(); // also calls invalidate_lcd()
  }

  bool finished() override {
    return false; // Exposure mode is continuous on ESP32, only physical/web
                  // STOP button halts it.
  }

  void render() override {
    print_k_iso();

    char buff[20];
    char error[8] = "- - - -";
    char speed[8] = "";

    if (tests_taken > 0) {
      // Statistical Correction: Add back one pulse period to account for the
      // discrete nature of the sensor. true_time = measured_time +
      // (measured_time / (counts - 1))
      float time = captured_time;
      if (captured_counts > 1) {
        // protect against division by zero, but its not possible for
        // captured_counts < 3 anyways
        time = captured_time * captured_counts / (captured_counts - 1);
      }
      float counts = captured_counts;

      if ((counts > EXPOSURE_COUNTS_MIN) && (counts < EXPOSURE_COUNTS_MAX) &&
          (time > 0) && (time < RESULT_MAX_MEASURED_TIME)) {

        counts = counts * 128;

        unsigned long calibration_value;

        if (Settings::KValue.value == 0) {
          calibration_value = (Settings::EVShift.value == 0)
                                  ? Settings::K12Exposure.value
                                  : Settings::K12ShiftedExposure.value;
        } else {
          calibration_value = (Settings::EVShift.value == 0)
                                  ? Settings::K14Exposure.value
                                  : Settings::K14ShiftedExposure.value;
        }

        float ev_error = Exposure::ev_error(counts, calibration_value);
        Format::ev_error(ev_error, error, 2);

        static float last_logged_time = 0;
        if (time != last_logged_time) {
          Serial.printf("EXPOSURE: %7s | Time: %.0f us | Counts: %.0f\n", error,
                        time, counts);
          last_logged_time = time;
        }
        Format::speed(time, speed);
      }
    }

    LCD.setCursor(4, 2);
    sprintf_P(buff, PSTR("Exp: %7s  "), error);
    LCD.print(buff);

    LCD.setCursor(6, 3);
    sprintf_P(buff, PSTR("S: %-6s  "), speed);
    LCD.print(buff);
  }

  void to_web_json(JsonObject &obj) override {
    // Always include current EV setting and nominal speed for real-time Web UI
    // updates
    float base_ev = (float)selected_item.value;
    obj["ev_setting"] = base_ev;
    obj["k_value"] = Settings::KValue.value ? "14.03" : "12.50";

    // Calculate nominal speed label for f/5.6 (EV 5 = 1s)
    float nom_speed_us = 1000000.0f * pow(2.0f, (base_ev - 5.0f) * -1.0f);
    LongSelectionItem target_speed = Exposure::nearest_speed(nom_speed_us);
    char label_buf[16];
    strcpy_P(label_buf, target_speed.label);

    // Replace LCD custom fraction glyph (\x07) with standard "1/" for the web
    String clean_label = String(label_buf);
    clean_label.replace("\x07", "1/");
    obj["nominal"] = clean_label;
    obj["expected_time"] = nom_speed_us;

    if (tests_taken == 0)
      return;

    // Statistical Correction: Add back one pulse period to account for the
    // discrete nature of the sensor.
    float time = captured_time;
    if (captured_counts > 1) {
      time = captured_time * captured_counts / (captured_counts - 1);
    }
    float counts = captured_counts;

    if ((counts > EXPOSURE_COUNTS_MIN) && (counts < EXPOSURE_COUNTS_MAX) &&
        (time > 0) && (time < RESULT_MAX_MEASURED_TIME)) {
      counts = counts * 128;
      unsigned long calibration_value;
      if (Settings::KValue.value == 0) {
        calibration_value = (Settings::EVShift.value == 0)
                                ? Settings::K12Exposure.value
                                : Settings::K12ShiftedExposure.value;
      } else {
        calibration_value = (Settings::EVShift.value == 0)
                                ? Settings::K14Exposure.value
                                : Settings::K14ShiftedExposure.value;
      }
      float ev_error = Exposure::ev_error(counts, calibration_value);
      obj["ev_error"] = ev_error;
      obj["time"] = time;

      // Calculate speed using the same helper function as the LCD screen
      char speed_b[16];
      Format::speed(time, speed_b);
      String clean_speed = String(speed_b);
      clean_speed.replace("\x07", "1/");
      obj["speed"] = clean_speed;
      obj["pulses"] = captured_counts;
    } else {
      // Always provide keys so the Web UI Javascript doesn't crash on undefined
      // properties
      obj["ev_error"] = 0.0f;
      obj["time"] = 0.0f;
      obj["speed"] = "OOB"; // Out of Bounds
      obj["pulses"] = captured_counts;
    }
  }
};

#endif
