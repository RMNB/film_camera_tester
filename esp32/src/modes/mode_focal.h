
/*

    Mode Focal
    Handles both Vertical (up/down) and Horizontal (left/right) curtain travel
   shutters. Curtain travel direction is detected automatically between
   Top/Bottom or Left/Right.

    Architecture Overview:
    - Optical Sensing: Uses Socket A photo IC on GPIO 18,
   19, and 21 (Sensors A, B, C).
    - High-Speed Timing: ESP32 hardware MCPWM Capture subsystem (CaptureHal)
   latches APB 80 MHz timer cycles (12.5 ns resolution) on GPIO edges in
   hardware IRAM ISRs.
    - Input Processing: Rotary encoder detents and pushbuttons generate FreeRTOS
   events via InputManager.
    - Web UI & Display: LCD (I2C) and WebSockets (via notify_web_ui) are updated
   concurrently.

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _MODE_FOCAL_H
#define _MODE_FOCAL_H

#include "../hal/capture_hal.h"
#include "config.h"

class ModeFocal : public Mode {
private:
  enum class FocalState : uint8_t { SETTLING, ARMED };
  FocalState _state = FocalState::SETTLING;
  uint32_t _dark_start_ms = 0;

  void scroll_view(bool forward) {
    if (result && result->tests_taken > 0) {
      int next_idx = selector->selected + (forward ? 1 : -1);
      if (next_idx < 0) {
        next_idx = 2;
      } else if (next_idx > 2) {
        next_idx = 0;
      }

      selector->selected = next_idx;
      result->selected_item = selector->selected_item();

      extern void notify_web_ui(bool);
      notify_web_ui(false);

      LCD.clear();
      char buff[21];
      snprintf(buff, sizeof(buff), "[%c|%c] %-9s",
               (uint8_t)SocketA.sensor_glyph(), (uint8_t)SocketB.sensor_glyph(),
               (vertical) ? ShortNameFocalVertical : ShortNameFocalHorizontal);
      LCD.setCursor(0, 0);
      LCD.print(buff);
      selector->show();

      // Force immediate redraw after LCD.clear() + submode switch (Time/Exp./Curt.)
      result->reprint();
    }
  }

public:
  bool vertical = true;

  template <byte N>
  ModeFocal(Requirement (&requirements)[N],
            LightUnitSocket *light_source_socket, SensorSocket *socket_a,
            bool vertical = true)
      : Mode(requirements, light_source_socket, socket_a), vertical(vertical) {
    result = new ResultFocal(1);
    result->frame_space =
        (vertical) ? Settings::FrameHeight.value : Settings::FrameWidth.value;

    selector = new ItemsSelector<long>(
        SelectionItems::ResultFocalFormat,
        SIZEOF(SelectionItems::ResultFocalFormat), 0, 15, 0);
    selector->set_format("%-5s");
  };

  /**
   * @brief Starts the Focal measurement mode.
   *
   * Synchronizes active format selector, configures the light source (pure DC
   * continuous HIGH or custom PWM based on Settings::FocalPWMMode), and arms
   * running state.
   */
  void start() {
    if (result && selector) {
      result->selected_item = selector->selected_item();
    }

    if (light_source->connected()) {
      // FocalPWMMode 0 = Pure DC continuous HIGH (noise-free baseline)
      // FocalPWMMode 1 = Custom high-frequency PWM dimming
      // Non-blocking 200 ms fan->LED stagger handled by LightUnitSocket timer
      if (Settings::FocalPWMMode.value == 1) {
        light_source->onRawPWM(Settings::FocalPWMFreq.value,
                               Settings::FocalPWMDuty.value,
                               Settings::FocalPWMBits.value);
      } else {
        light_source->on();
      }
    }

    result->num_of_tests =
        (result->selected_item.value == 3) ? Settings::Series.value : 1;
    result->sensor_space =
        (vertical)
            ? ((sockets[0]->device_id() == DeviceID::SENSOR_FP1) ? 22 : 20)
            : 32;

    _state = FocalState::SETTLING;
    _dark_start_ms = 0;
    running = true;
  }

  void stop() override {
    _state = FocalState::SETTLING;
    _dark_start_ms = 0;
    Mode::stop();
  }

  void selector_next() override {
    if (running && result && result->tests_taken > 0) {
      scroll_view(true);
    } else {
      Mode::selector_next();
    }
  }

  void selector_prev() override {
    if (running && result && result->tests_taken > 0) {
      scroll_view(false);
    } else {
      Mode::selector_prev();
    }
  }

  /**
   * @brief Waits until all three focal plane sensors (A, B, and C) are
   * continuously in the dark state for the specified duration (default 50 ms).
   *
   * Continuous Settling Timer: If any optical
   * flicker or curtain flutter occurs, the timer instantly resets to 0,
   * ensuring the camera shutter curtain is truly seated and closed before
   * arming high-speed capture.
   *
   * Low-Latency Event Draining:
   * The loop ticks every 5 ms via FreeRTOS delay, providing 5 ms response time
   * to physical abort (BTN_STOP).
   *
   * @param stable_ms Required continuous dark duration in milliseconds
   * (default: 50 ms).
   * @return true if all 3 sensors remained continuously covered; false if user
   * aborted via BTN_STOP.
   */
  bool wait_for_sensors_settled(uint32_t stable_ms = 50) {
    // Settings::SensorType: 0 = PIC0103SL (dark = HIGH), 1 = PIC0903SL (dark =
    // LOW)
    const int dark_state = (Settings::SensorType.value == 0) ? HIGH : LOW;

    // Check Socket A pins (GPIO 18, 19, 21) for Sensors A, B, and C
    auto are_sensors_dark = [&]() {
      return (digitalRead(SOCKET_A_SENSOR_PIN_1) == dark_state &&
              digitalRead(SOCKET_A_SENSOR_PIN_2) == dark_state &&
              digitalRead(SOCKET_A_SENSOR_PIN_3) == dark_state);
    };

    uint32_t dark_start_ms = 0;

    while (true) {
      // Drain queued input events non-blockingly from FreeRTOS queue
      InputEvent ev;
      while (InputManager::popEvent(ev)) {
        if (ev.type == InputEventType::BTN_STOP) {
          return false; // User requested abort via STOP button
        }
      }

      // Wait for non-blocking 200 ms fan->LED stagger to finish before measuring darkness
      if (light_source && light_source->isStarting()) {
        dark_start_ms = 0;
        InputManager::serviceIdle();
        delay(5);
        continue;
      }

      // Check unbroken optical darkness across all 3 sensors
      if (are_sensors_dark()) {
        if (dark_start_ms == 0) {
          dark_start_ms = millis(); // Start continuous stability window
        } else if (millis() - dark_start_ms >= stable_ms) {
          return true; // All 3 sensors continuously stable and ready!
        }
      } else {
        dark_start_ms =
            0; // Optical flicker or curtain movement detected: reset timer
      }

      InputManager::serviceIdle();
      delay(5); // 5 ms FreeRTOS cooperative yield (allows WiFi/AsyncTCP tasks
                // to run)
    }
  }

  /**
   * @brief Main non-blocking operational loop step for Focal Mode.
   *
   * State machine:
   * - SETTLING: Waits non-blockingly for all 3 sensors to remain continuously
   *   dark for 50 ms, then initializes and arms MCPWM capture.
   * - ARMED: Polls Capture.all_completed() non-blockingly; once all 3 channels
   *   latch, processes the shot, notifies Web UI, sounds buzzer, and returns to
   *   SETTLING for the next actuation.
   */
  void run() override {
    if (!running) {
      return;
    }

    if (_state == FocalState::SETTLING) {
      // Wait for non-blocking 200 ms fan->LED stagger to finish before settling/arming
      if (light_source && light_source->isStarting()) {
        _dark_start_ms = 0;
        return;
      }
      const int dark_state = (Settings::SensorType.value == 0) ? HIGH : LOW;
      bool all_dark = (digitalRead(SOCKET_A_SENSOR_PIN_1) == dark_state &&
                       digitalRead(SOCKET_A_SENSOR_PIN_2) == dark_state &&
                       digitalRead(SOCKET_A_SENSOR_PIN_3) == dark_state);
      if (all_dark) {
        if (_dark_start_ms == 0) {
          _dark_start_ms = millis();
        } else if (millis() - _dark_start_ms >= 50) {
          Capture.init(SOCKET_A_SENSOR_PIN_1, SOCKET_A_SENSOR_PIN_2,
                       SOCKET_A_SENSOR_PIN_3, -1, -1, -1,
                       (Settings::SensorType.value == 1));
          Capture.arm();
          _state = FocalState::ARMED;
        }
      } else {
        _dark_start_ms = 0;
      }
      return;
    }

    if (!Capture.all_completed()) {
      return;
    }

    // Retrieve latched cycle counts from the 3 capture channels
    CaptureResult res_a = Capture.get_result(0);
    CaptureResult res_b = Capture.get_result(1);
    CaptureResult res_c = Capture.get_result(2);

    _state = FocalState::SETTLING;
    _dark_start_ms = 0;

    // Convert APB 80 MHz clock cycles to half-microseconds (2,000,000
    // units/second)
    uint32_t start_a_val = CaptureHal::to_half_us(res_a.start_cycles);
    uint32_t stop_a_val = CaptureHal::to_half_us(res_a.end_cycles);
    uint32_t start_b_val = CaptureHal::to_half_us(res_b.start_cycles);
    uint32_t stop_b_val = CaptureHal::to_half_us(res_b.end_cycles);
    uint32_t start_c_val = CaptureHal::to_half_us(res_c.start_cycles);
    uint32_t stop_c_val = CaptureHal::to_half_us(res_c.end_cycles);

    // Save uncalibrated hardware capture values before NVRAM balance adjustments
    uint32_t raw_hw_start_a = start_a_val;
    uint32_t raw_hw_stop_a  = stop_a_val;
    uint32_t raw_hw_start_b = start_b_val;
    uint32_t raw_hw_stop_b  = stop_b_val;
    uint32_t raw_hw_start_c = start_c_val;
    uint32_t raw_hw_stop_c  = stop_c_val;

    // Apply Curtains Balance calibration offsets (0.01 ms steps = 20 half-us)
    int32_t op_bal_val = ((int32_t)Settings::OpeningBalance.value - 100) * 20;
    int32_t cl_bal_val = ((int32_t)Settings::ClosingBalance.value - 100) * 20;

    if (op_bal_val > 0) {
      start_c_val += op_bal_val;
    } else if (op_bal_val < 0) {
      uint32_t sub = -op_bal_val;
      start_c_val = (start_c_val > sub) ? (start_c_val - sub) : 0;
    }

    if (cl_bal_val > 0) {
      stop_c_val += cl_bal_val;
    } else if (cl_bal_val < 0) {
      uint32_t sub = -cl_bal_val;
      stop_c_val = (stop_c_val > sub) ? (stop_c_val - sub) : 0;
    }

    if (result && (running == true)) {
      if (result->finished()) {
        result->reset();
      } else {
        result->clear_measurements();
      }

      bool reversed = (start_c_val < start_a_val);
      static_cast<ResultFocal *>(result)->set_raw_hardware(
          raw_hw_start_a, raw_hw_stop_a, raw_hw_start_b, raw_hw_stop_b,
          raw_hw_start_c, raw_hw_stop_c, reversed);

      // Automatically detect shutter travel direction
      if (!reversed) {
        // Top-to-Bottom (Vertical) or Left-to-Right (Horizontal)
        result->add_measurement(start_a_val, stop_a_val);
        result->add_measurement(start_b_val, stop_b_val);
        result->add_measurement(start_c_val, stop_c_val);
        // Curtain Travel Times (To = Opening travel, Tc = Closing travel)
        result->add_measurement(start_a_val, start_c_val);
        result->add_measurement(stop_a_val, stop_c_val);
      } else {
        // Bottom-to-Top (Vertical) or Right-to-Left (Horizontal)
        result->add_measurement(start_c_val, stop_c_val);
        result->add_measurement(start_b_val, stop_b_val);
        result->add_measurement(start_a_val, stop_a_val);
        // Curtain Travel Times (To = Opening travel, Tc = Closing travel)
        result->add_measurement(start_c_val, start_a_val);
        result->add_measurement(stop_c_val, stop_a_val);
      }
      result->add_test();

      if ((result->num_of_tests == 1) || !result->finished()) {
        notify_web_ui(true);
        Buzzer.beep();
      } else {
        notify_web_ui(true);
        Buzzer.bebeep();
      }
    }
  }

  void calibrate() override {
    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(F("Sensor Balance      "));

    if (light_source->connected()) {
      if (Settings::FocalPWMMode.value == 1) {
        light_source->onRawPWM(Settings::FocalPWMFreq.value,
                               Settings::FocalPWMDuty.value,
                               Settings::FocalPWMBits.value);
      } else {
        light_source->on();
      }
    }

    uint32_t p1_to[5], p1_tc[5];
    uint32_t p2_to[5], p2_tc[5];
    uint8_t iter = 0;

    // Phase 1: Regular
    while (iter < 5) {
      LCD.setCursor(0, 1);
      LCD.print(F("Phase 1: Reg Orient "));
      LCD.setCursor(0, 2);
      char buf[21];
      snprintf(buf, sizeof(buf), "Shots: %d/5        ", iter);
      LCD.print(buf);
      LCD.setCursor(0, 3);
      LCD.print(F("Actuate Shutter...  "));

      CalibResult res = capture_one(p1_to, p1_tc, iter);
      if (res == CalibResult::CANCEL)
        goto cancel;
      if (res == CalibResult::SUCCESS) {
        iter++;
        snprintf(buf, sizeof(buf), "Shots: %d/5        ", iter);
        LCD.setCursor(0, 2);
        LCD.print(buf);
      }
      InputEvent ev;
      while (InputManager::popEvent(ev)) {
        if (ev.type == InputEventType::BTN_STOP)
          goto cancel;
      }
      delay(10);
    }

    // Flip Sensor
    Buzzer.bebeep();
    LCD.setCursor(0, 3);
    LCD.print(F("FLIP SENSOR! [START]"));
    {
      bool flipped = false;
      while (!flipped) {
        InputEvent ev;
        while (InputManager::popEvent(ev)) {
          if (ev.type == InputEventType::BTN_START)
            flipped = true;
          else if (ev.type == InputEventType::BTN_STOP)
            goto cancel;
        }
        InputManager::serviceIdle();
        delay(10);
      }
    }

    // Phase 2: Flipped
    iter = 0;
    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print(F("Sensor Balance      "));
    while (iter < 5) {
      LCD.setCursor(0, 1);
      LCD.print(F("Phase 2: Flipped   "));
      LCD.setCursor(0, 2);
      char buf[21];
      snprintf(buf, sizeof(buf), "Shots: %d/5        ", iter);
      LCD.print(buf);
      LCD.setCursor(0, 3);
      LCD.print(F("Actuate Shutter...  "));

      CalibResult res = capture_one(p2_to, p2_tc, iter);
      if (res == CalibResult::CANCEL)
        goto cancel;
      if (res == CalibResult::SUCCESS) {
        iter++;
        snprintf(buf, sizeof(buf), "Shots: %d/5        ", iter);
        LCD.setCursor(0, 2);
        LCD.print(buf);
      }
      InputEvent ev;
      while (InputManager::popEvent(ev)) {
        if (ev.type == InputEventType::BTN_STOP)
          goto cancel;
      }
      delay(10);
    }

    // Results
    {
      double avg1_to = 0, avg1_tc = 0, avg2_to = 0, avg2_tc = 0;
      for (int i = 0; i < 5; i++) {
        avg1_to += p1_to[i];
        avg1_tc += p1_tc[i];
        avg2_to += p2_to[i];
        avg2_tc += p2_tc[i];
      }
      float dTo_ms = (float)(avg1_to / 5.0 - avg2_to / 5.0) * 0.0005f / 2.0f;
      float dTc_ms = (float)(avg1_tc / 5.0 - avg2_tc / 5.0) * 0.0005f / 2.0f;

      LCD.clear();
      LCD.setCursor(0, 0);
      LCD.print(F("Balance Results     "));
      char buf[21];
      snprintf(buf, sizeof(buf), "Op Bal: %+.2f ms   ", dTo_ms);
      LCD.setCursor(0, 1);
      LCD.print(buf);
      snprintf(buf, sizeof(buf), "Cl Bal: %+.2f ms   ", dTc_ms);
      LCD.setCursor(0, 2);
      LCD.print(buf);
      LCD.setCursor(0, 3);
      LCD.print(F("[START] Save [STOP] "));

      bool done = false;
      while (!done) {
        InputEvent ev;
        while (InputManager::popEvent(ev)) {
          if (ev.type == InputEventType::BTN_START) {
            int op_idx = round(dTo_ms / 0.01f) + 100;
            int cl_idx = round(dTc_ms / 0.01f) + 100;
            if (op_idx < 0)
              op_idx = 0;
            if (op_idx > 200)
              op_idx = 200;
            if (cl_idx < 0)
              cl_idx = 0;
            if (cl_idx > 200)
              cl_idx = 200;
            Settings::OpeningBalance.update((byte)op_idx);
            Settings::ClosingBalance.update((byte)cl_idx);
            LCD.setCursor(0, 3);
            LCD.print(F("   SAVED! [STOP]    "));
            Buzzer.beep();
          } else if (ev.type == InputEventType::BTN_STOP) {
            done = true;
            break;
          }
        }
        InputManager::serviceIdle();
        delay(10);
      }
    }

  cancel:
    Capture.deinit();
    if (light_source->connected()) {
      light_source->off();
    }
    InputManager::flush();
    LCD.clear();
  }

private:
  enum class CalibResult { SUCCESS, RETRY, CANCEL };

  /**
   * @brief Captures a single calibration actuation for sensors A and C.
   *
   * Uses wait_for_sensors_settled() to ensure all 3 sensors (A, B, C) are
   * continuously covered and dark for 50 ms before arming the capture
   * peripheral.
   */
  CalibResult capture_one(uint32_t *to_arr, uint32_t *tc_arr, uint8_t idx) {
    // Wait for all 3 sensors (A, B, C) to be settled and continuously covered
    // for 50 ms
    if (!wait_for_sensors_settled()) {
      return CalibResult::CANCEL;
    }

    Capture.init(SOCKET_A_SENSOR_PIN_1, SOCKET_A_SENSOR_PIN_2,
                 SOCKET_A_SENSOR_PIN_3, -1, -1, -1,
                 (Settings::SensorType.value == 1));
    Capture.arm();
    while (!Capture.all_completed()) {
      InputEvent ev;
      while (InputManager::popEvent(ev)) {
        if (ev.type == InputEventType::BTN_STOP) {
          Capture.deinit();
          return CalibResult::CANCEL;
        }
      }
      InputManager::serviceIdle();
      delay(1);
    }
    CaptureResult res_a = Capture.get_result(0);
    CaptureResult res_c = Capture.get_result(2);
    uint32_t start_a = CaptureHal::to_half_us(res_a.start_cycles);
    uint32_t stop_a = CaptureHal::to_half_us(res_a.end_cycles);
    uint32_t start_c = CaptureHal::to_half_us(res_c.start_cycles);
    uint32_t stop_c = CaptureHal::to_half_us(res_c.end_cycles);
    if (start_a == 0 || start_c == 0)
      return CalibResult::RETRY;

    if (start_a < start_c) {
      to_arr[idx] = start_c - start_a;
      tc_arr[idx] = stop_c - stop_a;
    } else {
      to_arr[idx] = start_a - start_c;
      tc_arr[idx] = stop_a - stop_c;
    }

    // Sanity Check: Curtain travel must be between 0.5ms and 250ms
    // (1,000 to 500,000 half-us)
    if (to_arr[idx] < 1000 || to_arr[idx] > 500000 || tc_arr[idx] < 1000 ||
        tc_arr[idx] > 500000) {
      Buzzer.error();
      return CalibResult::RETRY;
    }

    Buzzer.beep();
    return CalibResult::SUCCESS;
  }
};

#endif