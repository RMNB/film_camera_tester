/*

    Focal Plane Shutter Result
    - times at three points of frame A/B/C
    - speed at the center
    - target speed (set or automatically detected)
    - EV error compared to target speed
    - curtains travel time To/Tc

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _RESULT_FOCAL_H
#define _RESULT_FOCAL_H

#include "settings.h"

#define EDGES_CORRECTION           ((Settings::FocalMath.value == 1) ? 12.25f : 0.0f)
#define OVERLAP_COMPENSATION       ((Settings::FocalMath.value == 1) ? 0.17f  : 0.0f)
#define OPENING_CURTAIN_CORRECTION ((Settings::FocalMath.value == 1) ? 29.0f  : 0.0f)
#define CLOSING_CURTAIN_CORRECTION ((Settings::FocalMath.value == 1) ? -17.0f : 0.0f)

class ResultFocal : public Result
{

public:
  uint32_t raw_hw_start[3] = {0, 0, 0};
  uint32_t raw_hw_stop[3]  = {0, 0, 0};
  bool travel_reversed = false;

  void set_raw_hardware(uint32_t start_a, uint32_t stop_a,
                        uint32_t start_b, uint32_t stop_b,
                        uint32_t start_c, uint32_t stop_c,
                        bool reversed)
  {
    raw_hw_start[0] = start_a;
    raw_hw_stop[0]  = stop_a;
    raw_hw_start[1] = start_b;
    raw_hw_stop[1]  = stop_b;
    raw_hw_start[2] = start_c;
    raw_hw_stop[2]  = stop_c;
    travel_reversed = reversed;
  }

  void reset() override
  {
    Result::reset();
    raw_hw_start[0] = raw_hw_start[1] = raw_hw_start[2] = 0;
    raw_hw_stop[0]  = raw_hw_stop[1]  = raw_hw_stop[2]  = 0;
    travel_reversed = false;
  }

  ResultFocal(uint8_t num_of_tests) : Result(num_of_tests) {
    // To
    stats[num_of_stats] = new Stats();
    num_of_stats++;
    // Tc
    stats[num_of_stats] = new Stats();
    num_of_stats++;
  };

  void add_test()
  {
    if (selected_item.value == 3)
    {

      float Toc = measurements[3]->time() * frame_ratio();
      stats[0]->add_test(num_of_tests, tests_taken, Toc);

      float Tcc = measurements[4]->time() * frame_ratio();
      stats[1]->add_test(num_of_tests, tests_taken, Tcc);

    }
    Result::add_test();
  };

  void render() override
  {
    if (finished())
    {
      if (measurements[1]->time() > RESULT_MAX_MEASURED_TIME)
      {
        print_error();
      }
      else
      {
        switch (selected_item.value)
        {
        case 0: // Time mode
          print_focal_time();
          break;
        case 1: // Exposure mode
          print_focal_exposure();
          break;
        case 2: // Curtains travel time mode
          print_focal_curtains_ab();
          break;
        case 3: // Average curtains travel time
          print_focal_average();
          break;
        }
      }
    }
    else if (tests_taken > 0)
    {
      if (measurements[1]->time() > RESULT_MAX_MEASURED_TIME)
      {
        print_error();
      }
      else
      {
        print_focal_curtains();
        print_tests_counter();
      }
    }
    else
    {
      print_running();
    }
  }

  void print_focal_time()
  {

    float Toc = measurements[3]->time() * frame_ratio();
    float Tcc = measurements[4]->time() * frame_ratio();

    float Ts = ((Toc + Tcc) * OVERLAP_COMPENSATION) / (2.0 * frame_space);

    float Ta = measurements[0]->time() + EDGES_CORRECTION + Ts;
    float Tb = measurements[1]->time();
    float Tc = measurements[2]->time() + EDGES_CORRECTION + Ts;

#ifdef ESP32
    char buff[32];
    char buff_a[16];
    char buff_b[16];
#else
    char buff[20];
    char buff_a[8];
    char buff_b[8];
#endif

    Format::time(Ta, buff_a);
    Format::speed(Tb, buff_b);

    sprintf_P(buff, PSTR("A %7s S: %-5s "), buff_a, buff_b);
    print_line(1, buff);

    Format::time(Tb, buff_a);
    Format::time(Toc, buff_b);

    sprintf_P(buff, PSTR("B %7s To %-7s"), buff_a, buff_b);
    print_line(2, buff);

    Format::time(Tc, buff_a);
    Format::time(Tcc, buff_b);

    sprintf_P(buff, PSTR("C %7s Tc %-7s"), buff_a, buff_b);
    print_line(3, buff);
  }

  void print_focal_exposure()
  {
    float Ts = ((measurements[3]->time() + measurements[4]->time()) * OVERLAP_COMPENSATION) / (2.0 * frame_space);

    float Ta = measurements[0]->time() + EDGES_CORRECTION + Ts;
    float Tb = measurements[1]->time();
    float Tc = measurements[2]->time() + EDGES_CORRECTION + Ts;

    LongSelectionItem target_speed = Exposure::nearest_speed(Tb);

    float ev_error;

    char buff[32];
    char buff_a[16];
    char buff_b[16];

    ev_error = Exposure::ev_error(Ta, Tb);
    Format::ev_error(ev_error, buff_a, 2);
    Format::speed(Tb, buff_b);

    sprintf_P(buff, PSTR("A %7s S: %-5s "), buff_a, buff_b);
    print_line(1, buff);

    Format::time(Tb, buff_a);
    ev_error = Exposure::ev_error(Tb, target_speed.value);
    Format::ev_error(ev_error, buff_b);

    sprintf_P(buff, PSTR("B %7s Er %-7s"), buff_a, buff_b);
    print_line(2, buff);

    ev_error = Exposure::ev_error(Tc, Tb);
    Format::ev_error(ev_error, buff_a, 2);

    sprintf_P(buff, PSTR("C %7s of %-5s "), buff_a, target_speed.label);
    print_line(3, buff);
  }

  void print_focal_curtains_ab()
  {
    char buff[32];
    char buff_a[16];
    char buff_b[16];

    float Toc = measurements[3]->time() * frame_ratio();
    float Tcc = measurements[4]->time() * frame_ratio();

    float Toa = (Exposure::time(measurements[0]->start, measurements[1]->start) + OPENING_CURTAIN_CORRECTION) * frame_ratio();
    float Tca = (Exposure::time(measurements[0]->stop, measurements[1]->stop) + CLOSING_CURTAIN_CORRECTION) * frame_ratio();

    Format::time(Toa, buff_a);
    Format::time(Tca, buff_b);

    sprintf_P(buff, PSTR("AB %7s   %7s"), buff_a, buff_b);
    print_line(1, buff);

    float Tob = (Exposure::time(measurements[1]->start, measurements[2]->start) - OPENING_CURTAIN_CORRECTION) * frame_ratio();
    float Tcb = (Exposure::time(measurements[1]->stop, measurements[2]->stop) - CLOSING_CURTAIN_CORRECTION) * frame_ratio();


    Format::time(Tob, buff_a);
    Format::time(Tcb, buff_b);

    sprintf_P(buff, PSTR("BC %7s   %7s"), buff_a, buff_b);
    print_line(2, buff);

    Format::time(Toc, buff_a);
    Format::time(Tcc, buff_b);

    sprintf_P(buff, PSTR("To %7s Tc%7s"), buff_a, buff_b);
    print_line(3, buff);
  }

  // Intermediate result for curtains average time
  void print_focal_curtains()
  {
    char buff[32];
    char buff_a[16];
    char buff_b[16];

    float Toc = measurements[3]->time() * frame_ratio();
    Format::time(Toc, buff_a);

    float Tcc = measurements[4]->time() * frame_ratio();
    Format::time(Tcc, buff_b);

    sprintf_P(buff, PSTR("To %7s Tc%7s"), buff_a, buff_b);
    print_line(1, buff);
  }

  void print_focal_average()
  {
    char buff[32];
    char buff_a[16];
    char buff_b[16];

    Format::time(stats[0]->min, buff_a);
    Format::time(stats[1]->min, buff_b);

    sprintf_P(buff, PSTR("Mn %7s   %7s"), buff_a, buff_b);
    print_line(1, buff);

    Format::time(stats[0]->avg, buff_a);
    Format::time(stats[1]->avg, buff_b);

    sprintf_P(buff, PSTR("Av %7s   %7s"), buff_a, buff_b);
    print_line(2, buff);

    Format::time(stats[0]->max, buff_a);
    Format::time(stats[1]->max, buff_b);

    sprintf_P(buff, PSTR("Mx %7s   %7s"), buff_a, buff_b);
    print_line(3, buff);
  }

  float frame_ratio()
  {
    return frame_space / sensor_space;
  }

  void to_web_json(JsonObject &obj) override {
    if (tests_taken == 0) return;
    
    float Toc = measurements[3]->time() * frame_ratio();
    float Tcc = measurements[4]->time() * frame_ratio();
    float Ts = ((Toc + Tcc) * OVERLAP_COMPENSATION) / (2.0 * frame_space);
    float Ta = measurements[0]->time() + EDGES_CORRECTION + Ts;
    float Tb = measurements[1]->time();
    float Tc = measurements[2]->time() + EDGES_CORRECTION + Ts;

    // Travel times between sensors
    float Toa = (Exposure::time(measurements[0]->start, measurements[1]->start) + OPENING_CURTAIN_CORRECTION) * frame_ratio();
    float Tca = (Exposure::time(measurements[0]->stop, measurements[1]->stop) + CLOSING_CURTAIN_CORRECTION) * frame_ratio();
    float Tob = (Exposure::time(measurements[1]->start, measurements[2]->start) - OPENING_CURTAIN_CORRECTION) * frame_ratio();
    float Tcb = (Exposure::time(measurements[1]->stop, measurements[2]->stop) - CLOSING_CURTAIN_CORRECTION) * frame_ratio();

    obj["submode"] = (int)selected_item.value;
    obj["ta"] = Ta;
    obj["tb"] = Tb;
    obj["tc"] = Tc;
    obj["time"] = Tb;
    obj["toc"] = Toc;
    obj["tcc"] = Tcc;
    obj["toa"] = Toa;
    obj["tob"] = Tob;
    obj["tca"] = Tca;
    obj["tcb"] = Tcb;

    LongSelectionItem nearest = Exposure::nearest_speed(Tb);
    String label = nearest.label;
    label.replace("\x07", "1/");
    obj["nominal"] = label;

    char speed_b[16];
    Format::speed(Tb, speed_b);
    String clean_speed = String(speed_b);
    clean_speed.replace("\x07", "1/");
    obj["speed"] = clean_speed;

    float ev_err_b = Exposure::ev_error(Tb, nearest.value);
    float ev_err_a = Exposure::ev_error(Ta, Tb);
    float ev_err_c = Exposure::ev_error(Tc, Tb);
    obj["ev_error"] = ev_err_b;
    obj["ev_error_a"] = ev_err_a;
    obj["ev_error_b"] = ev_err_b;
    obj["ev_error_c"] = ev_err_c;
    obj["ev_error_ac"] = (Ta > 0 && Tc > 0) ? Exposure::ev_error(Ta, Tc) : 0.0f;

    if (num_of_stats > 1 && stats[0] && stats[1]) {
      JsonObject s0 = obj["stats_to"].to<JsonObject>();
      s0["min"] = stats[0]->min;
      s0["max"] = stats[0]->max;
      s0["avg"] = stats[0]->avg;
      JsonObject s1 = obj["stats_tc"].to<JsonObject>();
      s1["min"] = stats[1]->min;
      s1["max"] = stats[1]->max;
      s1["avg"] = stats[1]->avg;
    }

    // --- Pure Hardware Capture (uncalibrated, no NVRAM balance, no empirical offsets) ---
    float hw_a_us = (raw_hw_stop[0] >= raw_hw_start[0] && raw_hw_stop[0] > 0) ? Exposure::time(raw_hw_start[0], raw_hw_stop[0]) : 0.0f;
    float hw_b_us = (raw_hw_stop[1] >= raw_hw_start[1] && raw_hw_stop[1] > 0) ? Exposure::time(raw_hw_start[1], raw_hw_stop[1]) : 0.0f;
    float hw_c_us = (raw_hw_stop[2] >= raw_hw_start[2] && raw_hw_stop[2] > 0) ? Exposure::time(raw_hw_start[2], raw_hw_stop[2]) : 0.0f;

    // --- NVRAM Balanced values (after Opening/Closing balance, before empirical offsets) ---
    float bal_a_us = (!travel_reversed) ? measurements[0]->time() : measurements[2]->time();
    float bal_b_us = measurements[1]->time();
    float bal_c_us = (!travel_reversed) ? measurements[2]->time() : measurements[0]->time();

    // Raw curtain travel intervals (without OPENING/CLOSING_CURTAIN_CORRECTION)
    float toa_raw = Exposure::time(measurements[0]->start, measurements[1]->start) * frame_ratio();
    float tob_raw = Exposure::time(measurements[1]->start, measurements[2]->start) * frame_ratio();
    float tca_raw = Exposure::time(measurements[0]->stop, measurements[1]->stop) * frame_ratio();
    float tcb_raw = Exposure::time(measurements[1]->stop, measurements[2]->stop) * frame_ratio();

    // NVRAM Balance offsets in microseconds
    float op_bal_us = ((int32_t)Settings::OpeningBalance.value - 100) * 10.0f;
    float cl_bal_us = ((int32_t)Settings::ClosingBalance.value - 100) * 10.0f;

    // Relative timestamps in microseconds normalized to first edge arrival
    uint32_t min_start = raw_hw_start[0];
    if (raw_hw_start[1] < min_start) min_start = raw_hw_start[1];
    if (raw_hw_start[2] < min_start) min_start = raw_hw_start[2];

    float t0_start_a = Exposure::time(min_start, raw_hw_start[0]);
    float t0_stop_a  = Exposure::time(min_start, raw_hw_stop[0]);
    float t0_start_b = Exposure::time(min_start, raw_hw_start[1]);
    float t0_stop_b  = Exposure::time(min_start, raw_hw_stop[1]);
    float t0_start_c = Exposure::time(min_start, raw_hw_start[2]);
    float t0_stop_c  = Exposure::time(min_start, raw_hw_stop[2]);

    JsonObject rawObj = obj["raw"].to<JsonObject>();
    rawObj["hw_ta"] = hw_a_us;
    rawObj["hw_tb"] = hw_b_us;
    rawObj["hw_tc"] = hw_c_us;
    rawObj["bal_ta"] = bal_a_us;
    rawObj["bal_tb"] = bal_b_us;
    rawObj["bal_tc"] = bal_c_us;
    rawObj["toa"] = toa_raw;
    rawObj["tob"] = tob_raw;
    rawObj["tca"] = tca_raw;
    rawObj["tcb"] = tcb_raw;
    rawObj["toc"] = Toc;
    rawObj["tcc"] = Tcc;
    rawObj["reversed"] = travel_reversed;

    JsonObject nvramObj = obj["nvram_balance"].to<JsonObject>();
    nvramObj["op_us"] = op_bal_us;
    nvramObj["cl_us"] = cl_bal_us;
    nvramObj["op_raw"] = (int)Settings::OpeningBalance.value;
    nvramObj["cl_raw"] = (int)Settings::ClosingBalance.value;

    JsonObject offsetsObj = obj["offsets"].to<JsonObject>();
    offsetsObj["ts"] = Ts;
    offsetsObj["edge_corr"] = EDGES_CORRECTION;
    offsetsObj["total_edge_offset"] = EDGES_CORRECTION + Ts;
    offsetsObj["op_curt_corr"] = OPENING_CURTAIN_CORRECTION;
    offsetsObj["cl_curt_corr"] = CLOSING_CURTAIN_CORRECTION;
    obj["focal_math"] = Settings::FocalMath.value;

    JsonObject tsObj = obj["timestamps"].to<JsonObject>();
    tsObj["a_start"] = t0_start_a;
    tsObj["a_stop"]  = t0_stop_a;
    tsObj["b_start"] = t0_start_b;
    tsObj["b_stop"]  = t0_stop_b;
    tsObj["c_start"] = t0_start_c;
    tsObj["c_stop"]  = t0_stop_c;
  }

private:
  void print_line(uint8_t row, char *str)
  {
    str[20] = '\0';
    LCD.setCursor(0, row);
    LCD.print(str);
  }

};

#endif