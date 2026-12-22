/*

    Mode Simple Flash

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _MODE_FLASH_SIMPLE_H
#define _MODE_FLASH_SIMPLE_H

#include "../hal/capture_hal.h"

class ModeFlashSimple : public Mode
{
private:
  bool _armed = false;

public:
  template <byte N>
  ModeFlashSimple(Requirement (&requirements)[N], LightUnitSocket *light_source_socket, SensorSocket *socket_a, SensorSocket *socket_b) : Mode(requirements, light_source_socket, socket_a, socket_b)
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
      // Shutter Sensor: Socket A, Sensor 2 (GPIO 19)
      // Flash Sensor: Socket B, Sensor 1 (GPIO 22)
      Capture.init(SOCKET_A_SENSOR_PIN_2, SOCKET_B_SENSOR_PIN_1, -1, -1, -1, -1, (Settings::SensorType.value == 1));
      Capture.arm();
      _armed = true;
      return;
    }

    if (!Capture.all_completed()) {
      return;
    }

    CaptureResult res_shutter = Capture.get_result(0);
    CaptureResult res_flash = Capture.get_result(1);
    _armed = false;

    if (result && running == true && res_shutter.start_cycles > 0 && res_shutter.end_cycles > res_shutter.start_cycles) {
      if (result->finished()) {
        result->reset();
      } else {
        result->clear_measurements();
      }

      uint32_t open_val = CaptureHal::to_half_us(res_shutter.start_cycles);
      uint32_t close_val = CaptureHal::to_half_us(res_shutter.end_cycles);
      uint32_t flash_val = (res_flash.start_cycles > 0) ? CaptureHal::to_half_us(res_flash.start_cycles) : 0;

      result->add_measurement(open_val, close_val);
      result->add_measurement(flash_val, open_val);
      result->add_test();

      notify_web_ui(true);
      Buzzer.beep();
    }
  }
};

#endif
