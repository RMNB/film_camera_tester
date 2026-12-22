/*

    Mode Light Source

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _MODE_LIGHT_SOURCE_H
#define _MODE_LIGHT_SOURCE_H

class ModeLightSource : public Mode
{

public:
  template <byte N>
  ModeLightSource(Requirement (&requirements)[N], LightUnitSocket *light_source_socket) : Mode(requirements, light_source_socket)
  {
    result = new ResultLightSource(0);

    selector = new ItemsSelector<long>(SelectionItems::EV, SIZEOF(SelectionItems::EV), 9, 15, 0);
    selector->set_format("EV %2s");

    // Initialize selected_item to prevent crash in to_web_json
    result->selected_item = selector->selected_item();
  };

  void start()
  {
    running = true;
    light_source->onEV(Settings::KValue.value, (selector->selected + Settings::EVShift.value));
    _selected = -1; // Force an immediate refresh of LCD and LED output
  }

  void stop()
  {
    light_source->off();
    running = false;
  }

  void run()
  {
    if (_selected != selector->selected || _last_k != Settings::KValue.value || _last_shift != Settings::EVShift.value)
    {
      _selected = selector->selected;
      _last_k = Settings::KValue.value;
      _last_shift = Settings::EVShift.value;

      result->selected_item = selector->selected_item();
      // Force immediate redraw when EV, K value, or EV shift changes
      result->reprint();
      selector->show();
      notify_web_ui(true);
      light_source->setEV(_last_k, (_selected + _last_shift));
    }

    InputEvent ev;
    while (InputManager::popEvent(ev)) {
      if (ev.type == InputEventType::BTN_HOLD_CALIB) {
        calibrate();
        _selected = -1;
        break;
      } else if (ev.type == InputEventType::BTN_STOP) {
        stop();
        break;
      }
    }

    yield();
  }

private:
  int _selected = -1;
  byte _last_k = 255;
  byte _last_shift = 255;

public:
  void calibrate() {
    bool cal_running = true;
    int ev_idx = selector->selected + Settings::EVShift.value;
    int k = Settings::KValue.value;

    LEDCTable current_table;
    if (k == 0) {
      current_table = Settings::K12LEDC.value;
    } else {
      current_table = Settings::K14LEDC.value;
    }

    uint32_t freq = current_table.stops[ev_idx].freq;
    uint32_t duty = current_table.stops[ev_idx].duty;
    uint8_t bits = current_table.stops[ev_idx].bits;

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print("CALIBRATION");
    LCD.setCursor(0, 1);
    LCD.print(k == 0 ? "K: 12.50" : "K: 14.03");
    LCD.setCursor(0, 2);
    LCD.print("EV: ");
    LCD.print(ev_idx + 5);

    // Initial update
    LCD.setCursor(0, 3);
    LCD.print("Duty: ");
    LCD.print(duty);

    InputManager::flush();
    do {
      InputEvent input_event;
      int enc_val = 0;
      while (InputManager::popEvent(input_event)) {
        if (input_event.type == InputEventType::ENC_CW) {
          enc_val += (Settings::ScrollDirection.value == 1) ? -1 : 1;
        } else if (input_event.type == InputEventType::ENC_CCW) {
          enc_val += (Settings::ScrollDirection.value == 1) ? 1 : -1;
        } else if (input_event.type == InputEventType::BTN_START) {
          current_table.stops[ev_idx].duty = duty;
          if (k == 0) {
            Settings::K12LEDC.update(current_table);
          } else {
            Settings::K14LEDC.update(current_table);
          }
          Buzzer.beep();
          cal_running = false;
        } else if (input_event.type == InputEventType::BTN_STOP) {
          cal_running = false;
        }
      }

      if (enc_val != 0) {
        // Apply adjustment (multiply by ticks for faster movement)
        int32_t new_duty = (int32_t)duty + enc_val;

        if (new_duty < 0)
          new_duty = 0;
        if (new_duty > ((1 << bits) - 1))
          new_duty = (1 << bits) - 1;

        duty = (uint32_t)new_duty;

        light_source->setRawPWM(freq, duty, bits);

        LCD.setCursor(6, 3);
        LCD.print(duty);
        LCD.print("    ");
      }


      InputManager::serviceIdle();
      delay(10);
    } while (cal_running);

    LCD.clear();
    // After returning, the main loop will refresh text and setEV because we set
    // selected = -1
  }

};

#endif
