/*

    Mode Exposure

    Copyright (C) 2022  Serhiy Rozum

*/
#pragma once

#ifndef _MODE_EXPOSURE_H
#define _MODE_EXPOSURE_H

#include "../exposure_counter.h"

#define EV12_INDEX 7
#define EV13_INDEX 8

class ModeExposure : public Mode
{

public:
  template <byte N>
  ModeExposure(Requirement (&requirements)[N], LightUnitSocket *light_source_socket, SensorSocket *socket_b) : Mode(requirements, light_source_socket, socket_b)
  {
    result = new ResultExposure(1);

    selector = new ItemsSelector<long>(SelectionItems::EV, SIZEOF(SelectionItems::EV), 9, 15, 0);
    selector->set_format("EV %2s");
    if (result && selector) {
        result->selected_item = selector->selected_item();
    }
  };

  void start()
  {
    running = true;
    light_source->onEV(Settings::KValue.value, (selector->selected + Settings::EVShift.value));
    Counter.start();
  }

  void stop()
  {
    running = false;
    Counter.stop();
    light_source->off();
    if (result) result->reset();
  }

  void run()
  {
    // Exposure staff
    if (Counter.available()) {
      unsigned long t = Counter.time();
      if (Counter.counts > 2 && t > 0 && t < 2000000) {
        ((ResultExposure*)result)->add_test(Counter.counts, t, selector->selected_item().value);
        result->print();
        notify_web_ui(true);
        Buzzer.beep();
      }
      Counter.reset();
    }

    if (_selected != selector->selected || _last_k != Settings::KValue.value || _last_shift != Settings::EVShift.value)
    {
      _selected = selector->selected;
      _last_k = Settings::KValue.value;
      _last_shift = Settings::EVShift.value;
      selector->show();
      if (result && selector) {
        result->selected_item = selector->selected_item();
        // Defer LCD redraw to ModeMgr.update() after EV / K / EVShift change
        result->invalidate_lcd();
      }
      notify_web_ui(false);

      light_source->setEV(_last_k, (_selected + _last_shift));
    }

    // Stop condition
    InputEvent ev;
    while (InputManager::popEvent(ev))
    {
      if (ev.type == InputEventType::BTN_STOP)
      {
        stop();
      }
    }

    yield();
  }

private:
  int _selected = -1;
  byte _last_k = 255;
  byte _last_shift = 255;

public:
  void calibrate()
  {
    LCD.clear();
    Buzzer.beep();

    LCD.setCursor(0, 0);
    LCD.print(F("Exposure Calib      "));
    LCD.setCursor(0, 3);
    LCD.print(F("[STOP] to Cancel    "));

    unsigned long val;

    // Helper to run one calibration point with LCD progress and cancel check
    auto run_step = [&](uint8_t step_num, const char *label, byte k, byte ev, bool first_step) -> bool {
      InputEvent ev_input;
      while (InputManager::popEvent(ev_input)) {
        if (ev_input.type == InputEventType::BTN_STOP) return false;
      }
      char stepBuf[21];
      snprintf(stepBuf, sizeof(stepBuf), "Step %u/4: %-10s", step_num, label);
      LCD.setCursor(0, 1);
      LCD.print(stepBuf);
      LCD.setCursor(0, 2);
      LCD.print(F("Stabilizing...      "));

      val = calibration_value(k, ev, first_step);
      return (val != 0); // calibration_value returns 0 on cancel
    };

    if (!run_step(1, "K12 EV12", 0, EV12_INDEX, true)) goto cancel;
    Settings::K12Exposure.update(val);

    if (!run_step(2, "K14 EV12", 1, EV12_INDEX, false)) goto cancel;
    Settings::K14Exposure.update(val);

    if (!run_step(3, "K12 EV13", 0, EV13_INDEX, false)) goto cancel;
    Settings::K12ShiftedExposure.update(val);

    if (!run_step(4, "K14 EV13", 1, EV13_INDEX, false)) goto cancel;
    Settings::K14ShiftedExposure.update(val);

    light_source->off();
    Buzzer.bebeep();
    goto end;

cancel:
    light_source->off();
    Buzzer.error();

end:
    Counter.reset();
    LCD.clear();
  }

  unsigned long calibration_value(byte k, byte ev, bool stagger_fan = false)
  {
    if (stagger_fan) {
      light_source->onEV(k, ev); // Non-blocking 200 ms fan->LED stagger
    } else {
      light_source->setEV(k, ev);
    }
    
    // Non-blocking settling delay (1.0 s + 0.2 s if fan-staggered) with cancel & Web UI keepalive
    unsigned long settle_ms = stagger_fan ? 1200UL : 1000UL;
    unsigned long start = millis();
    while (millis() - start < settle_ms) {
      InputEvent ev_in;
      while (InputManager::popEvent(ev_in)) {
        if (ev_in.type == InputEventType::BTN_STOP) return 0;
      }
      InputManager::serviceIdle();
      delay(10);
    }
    
    return Counter.calibrate([](uint8_t sample, uint8_t total) {
      char buf[21];
      snprintf(buf, sizeof(buf), "Sample %2u/%-2u        ", sample, total);
      LCD.setCursor(0, 2);
      LCD.print(buf);
    });
  }

};

#endif
