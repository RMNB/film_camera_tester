/*

    Mode Simple Continuous

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _MODE_SIMPLE_H
#define _MODE_SIMPLE_H

#include "../hal/capture_hal.h"

class ModeSimple : public Mode
{
private:
  bool _armed = false;

public:
  template <byte N>
  ModeSimple(Requirement (&requirements)[N], LightUnitSocket *light_source_socket, SensorSocket *socket_a, byte num_of_tests) : Mode(requirements, light_source_socket, socket_a)
  {
    result = new ResultSimple(num_of_tests);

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
      // Socket A Sensor 2 (Center)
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
