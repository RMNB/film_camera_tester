/*

    Mode Result
    - hold measurements
    - format and print measurements

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _RESULT_H
#define _RESULT_H

#include <Arduino.h>

#include <ArduinoJson.h>
#include "settings.h"

#define RESULT_MAX_MEASUREMENTS 5          // Max in Focal Flash mode Exp x3 + Flash x2 = 5
#define RESULT_MAX_STATS 2                 // Max in Focal Avg mode
#define RESULT_MIN_MEASURED_TIME 10.0f     // 10 µs min (~1/100,000s)
#define RESULT_MAX_MEASURED_TIME 10000000L // 10s

#define CENTER_CORRECTION ((Settings::SimpleType.value == 1) ? 7.87f : 0.0f)

class Measurement
{
public:
  unsigned long start;
  unsigned long stop;

  Measurement(unsigned long start, unsigned long stop) : start(start), stop(stop){};

  float time()
  {
    return Exposure::time(start, stop);
  };
};

class Stats
{
public:
  float min = 0;
  float max = 0;
  float avg = 0;

  Stats(){};
  Stats(float min, float max, float avg) : min(min), max(max), avg(avg){};

  void add_test(uint8_t num_of_tests, uint8_t tests_taken, float value)
  {
    // first test automatically resets stats
    if (tests_taken == 0)
    {
      min = value;
      max = value;
      avg = (float)value / num_of_tests;
    }
    else
    {
      if (value < min)
        min = value;
      if (value > max)
        max = value;
      avg += (float)value / num_of_tests;
    }
  };
};

class Result
{

public:
  Measurement *measurements[RESULT_MAX_MEASUREMENTS];
  uint8_t num_of_measurements = 0;

  Stats *stats[RESULT_MAX_STATS];
  uint8_t num_of_stats = 0;

  uint8_t num_of_tests;
  uint8_t tests_taken = 0;

  // Marks cached LCD output stale without drawing immediately.
  // Used when a redraw must be deferred to ModeMgr.update() on Core 1:
  //   - Result::add_test() & Result::reset() (data-only updates)
  //   - ModeManager::update() (after LCD.clear() / header refresh)
  //   - ModeManager::selector_next() / selector_prev() (safe when mode is idle)
  //   - ModeExposure::run() (on EV / K / EVShift change)
  //   - WebServerHandler (Core 0 WebSocket updates to kValue / evShift / evOutput)
  void invalidate_lcd()
  {
    lcd_printed = false;
  }

  // for ResultFocal
  float frame_space;
  float sensor_space;

  LongSelectionItem selected_item;

  Result(uint8_t num_of_tests) : num_of_tests(num_of_tests){};

  virtual ~Result()
  {
    clear_measurements();
    clear_stats();
  }

  void add_measurement(unsigned long start, unsigned long stop)
  {
    if (num_of_measurements < RESULT_MAX_MEASUREMENTS)
    {
      measurements[num_of_measurements] = new Measurement(start, stop);
      num_of_measurements++;
    }
  }

  virtual void add_test()
  {
    tests_taken++;
    invalidate_lcd();
  };

  virtual bool finished()
  {
    return tests_taken == num_of_tests;
  }

  // Result output methods (Template Method pattern)
  // ModeMgr.update() calls print() on every loop() iteration. Together with
  // AsyncLCD (non-blocking shadow framebuffer + Core 0 diff flush), this skips
  // redundant formatting/math until state is invalidated or forced via reprint().
  void print(bool force = false)
  {
    if (!force && lcd_printed)
      return;
    render();
    lcd_printed = true;
  }

  // Forces an immediate redraw regardless of lcd_printed (e.g., view scroll).
  void reprint()
  {
    print(true);
  }

  void print_time(float &time, char row = 1)
  {
    if (time < RESULT_MIN_MEASURED_TIME || isnan(time) || isinf(time))
    {
      LCD.setCursor(0, row);
      LCD.print(F("T:   --    S: --    "));
      return;
    }

    char buff[32];
    char buff_a[16];
    char buff_b[16];

    Format::time(time, buff_a);
    Format::speed(time, buff_b);

    sprintf_P(buff, PSTR("T: %7s S: %-5s "), buff_a, buff_b);
    LCD.setCursor(0, row);
    LCD.print(buff);
  }

  void print_tests_counter()
  {
    if (num_of_tests > 1)
    {
      char buff[32];
      sprintf_P(buff, PSTR("Test %2d of %2d"), tests_taken, num_of_tests);
      LCD.setCursor(0, 3);
      LCD.print(buff);
    }
  }

  void print_k_iso()
  {
    char buff[32];

    sprintf_P(buff, PSTR("ISO: 100   K: %-5s%-1s"), (Settings::KValue.value ? "14.03" : "12.50"), (Settings::EVShift.value ? "\x4" : ""));

    LCD.setCursor(0, 1);
    LCD.print(buff);
  }

  void print_running()
  {
    LCD.setCursor(4, 2);
    LCD.print(F("Running..."));
  }

  void print_error()
  {
    LCD.setCursor(4, 2);
    LCD.print(F("Error"));
  }

  void print_calibration()
  {
    LCD.setCursor(3, 2);
    LCD.print(F("Calibrating..."));
  }

  virtual void reset()
  {
    tests_taken = 0;
    invalidate_lcd();
    clear_measurements();
  }

  virtual void to_web_json(JsonObject &obj) {};

  // Destructor methods

  void clear_measurements()
  {
    for (uint8_t i = 0; i < num_of_measurements; i++)
    {
      delete measurements[i];
      measurements[i] = NULL;
    }
    num_of_measurements = 0;
  }

  void clear_stats()
  {
    for (uint8_t i = 0; i < num_of_stats; i++)
    {
      delete stats[i];
      stats[i] = NULL;
    }
    num_of_stats = 0;
  }

protected:
  // Subclasses implement their LCD drawing here; Result::print() handles dirty tracking.
  virtual void render() {}

private:
  // Volatile because WebServerHandler (Core 0) can call invalidate_lcd() asynchronously.
  volatile bool lcd_printed = false;
};

#endif
