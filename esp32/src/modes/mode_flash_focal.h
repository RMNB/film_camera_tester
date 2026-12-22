/*

    Mode Flash Sync Focal Shutter

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _MODE_FLASH_FOCAL_H
#define _MODE_FLASH_FOCAL_H

#include "../hal/capture_hal.h"

class ModeFlashFocal : public Mode
{
private:
  bool _armed = false;

public:
  template <byte N>
  ModeFlashFocal(Requirement (&requirements)[N], LightUnitSocket *light_source_socket, SensorSocket *socket_a, SensorSocket *socket_b) : Mode(requirements, light_source_socket, socket_a, socket_b)
  {
    result = new ResultFlashSync(1);
  };

  void start() override {
    _armed = false;
    Mode::start();
  }

  void stop() override {
    _armed = false;
    Mode::stop();
  }

  void run() override {
    if (!running) {
      return;
    }

    if (!_armed) {
      // Wait for non-blocking 200 ms fan->LED stagger to finish before arming
      if (light_source && light_source->isStarting()) {
        return;
      }
      // 3 hardware capture channels on ESP32 MCPWM:
      // Ch 0: Sensor A (Left, Pin 18)
      // Ch 1: Sensor C (Right, Pin 21)
      // Ch 2: Flash Sensor (Socket B, Pin 22)
      Capture.init(SOCKET_A_SENSOR_PIN_1, SOCKET_A_SENSOR_PIN_3,
                   SOCKET_B_SENSOR_PIN_1, -1, -1, -1, (Settings::SensorType.value == 1));
      Capture.arm();
      _armed = true;
      return;
    }

    if (!Capture.all_completed()) {
      return;
    }

    CaptureResult res_a = Capture.get_result(0);
    CaptureResult res_c = Capture.get_result(1);
    CaptureResult res_f = Capture.get_result(2);
    _armed = false;

    if (result && running == true && res_a.start_cycles > 0 && res_a.end_cycles > res_a.start_cycles) {
      if (result->finished()) {
        result->reset();
      } else {
        result->clear_measurements();
      }

      uint32_t sa_start = CaptureHal::to_half_us(res_a.start_cycles);
      uint32_t sa_stop = CaptureHal::to_half_us(res_a.end_cycles);
      uint32_t sc_start = CaptureHal::to_half_us(res_c.start_cycles);
      uint32_t sc_stop = CaptureHal::to_half_us(res_c.end_cycles);
      uint32_t f_val = (res_f.start_cycles > 0) ? CaptureHal::to_half_us(res_f.start_cycles) : 0;

      if (sa_start < sc_start) {
        // A->C (Up-to-Down shutter or Right-to-Left)
        result->add_measurement(sa_start, sa_stop);
        // +X
        result->add_measurement(sc_start, f_val);
        // X-D
        result->add_measurement(f_val, sa_stop);
        // -X (FP)
        result->add_measurement(f_val, sa_start);
      } else {
        // C->A
        result->add_measurement(sc_start, sc_stop);
        // +X
        result->add_measurement(sa_start, f_val);
        // X-D
        result->add_measurement(f_val, sc_stop);
        // -X (FP)
        result->add_measurement(f_val, sc_start);
      }
      result->add_test();

      notify_web_ui(true);
      Buzzer.beep();
    }
  }
};

#endif
