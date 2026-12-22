/*

    Mode Leaf Shutter Efficiency
    - laser sensor

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _MODE_LEAF_EFFICIENCY_H
#define _MODE_LEAF_EFFICIENCY_H

#include "../hal/capture_hal.h"

class ModeLeafEfficiency : public Mode
{
private:
  bool _armed = false;

public:
  template <byte N>
  ModeLeafEfficiency(Requirement (&requirements)[N], LightUnitSocket *light_source_socket, SensorSocket *socket_a) : Mode(requirements, light_source_socket, socket_a)
  {
    result = new ResultLeafEfficiency(2);

    set_speeds_selector();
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
      // Socket A Sensor 2 is on GPIO 19
      Capture.init(SOCKET_A_SENSOR_PIN_2, -1, -1, -1, -1, -1, (Settings::SensorType.value == 1));
      Capture.arm();
      _armed = true;
      return;
    }

    if (!Capture.is_completed(0)) {
      return;
    }

    CaptureResult res = Capture.get_result(0);
    _armed = false;

    if (result && running == true) {
      if (result->finished()) {
        result->reset();
      } else {
        result->clear_measurements();
      }

      result->add_measurement(CaptureHal::to_half_us(res.start_cycles),
                              CaptureHal::to_half_us(res.end_cycles));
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
};

#endif
