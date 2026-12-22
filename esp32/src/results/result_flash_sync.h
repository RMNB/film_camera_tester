/*

    Flash Sync Result
    - print standadr exposure time line
    - detect X or M delay
    format and print accordingly

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _RESULT_FLASH_SYNC_H
#define _RESULT_FLASH_SYNC_H

#include <Arduino.h>

class ResultFlashSync : public Result
{

public:
  ResultFlashSync(uint8_t num_of_tests) : Result(num_of_tests){};

  void render() override
  {
    if (finished())
    {
      if (num_of_measurements == 0 || measurements[0] == nullptr)
      {
        print_error();
        return;
      }

      float T = measurements[0]->time() + CENTER_CORRECTION;

      if (T < RESULT_MIN_MEASURED_TIME || isnan(T) || isinf(T))
      {
        print_error();
      }
      else
      {
        print_time(T);
        print_flash_sync();
      }
    }
    else
    {
      print_running();
    }
  };

  void print_flash_sync()
  {
    char buff[20];
    char buff_a[8];
    char buff_b[8];

    if (num_of_measurements == 2 && measurements[1] != nullptr)
    {
      // Simple
      float D = measurements[1]->time();

      char delayChar = (D > 0) ? 'M' : 'X';

      Format::time(D, buff_a);

      sprintf_P(buff, PSTR("%c: %7s"), delayChar, buff_a);
      LCD.setCursor(0, 2);
      LCD.print(buff);
    }
    else if (num_of_measurements >= 4 && measurements[1] != nullptr && measurements[2] != nullptr && measurements[3] != nullptr)
    {
      // Focal
      if (measurements[3]->time() > 0)
      {
        // FP
        float FP = measurements[3]->time();

        Format::time(FP, buff_a);

        sprintf_P(buff, PSTR("FP: %7s"), buff_a);
        LCD.setCursor(0, 2);
        LCD.print(buff);
      }
      else
      {
        // X
        float X = measurements[1]->time();
        float D = measurements[2]->time();

        Format::time(X, buff_a);

        sprintf_P(buff, PSTR("+X: %7s"), buff_a);
        LCD.setCursor(0, 2);
        LCD.print(buff);

        Format::time(D, buff_b);

        sprintf_P(buff, PSTR("XD: %7s"), buff_b);
        LCD.setCursor(0, 3);
        LCD.print(buff);
      }
    }
  }

  void to_web_json(JsonObject &obj) override {
    if (tests_taken == 0 || num_of_measurements == 0 || measurements[0] == nullptr) return;
    float T = measurements[0]->time() + CENTER_CORRECTION;
    obj["time"] = T;
    
    if (num_of_measurements == 2 && measurements[1] != nullptr) {
      float D = measurements[1]->time();
      obj["delay"] = D;
      obj["sync_type"] = (D > 0) ? "M" : "X";
    } else if (num_of_measurements >= 4 && measurements[1] != nullptr && measurements[2] != nullptr && measurements[3] != nullptr) {
      if (measurements[3]->time() > 0) {
        obj["fp"] = measurements[3]->time();
        obj["sync_type"] = "FP";
      } else {
        obj["plus_x"] = measurements[1]->time();
        obj["x_d"] = measurements[2]->time();
        obj["sync_type"] = "X";
      }
    }
  }

};

#endif

