/*

    Light Source Result
    - print info

    Copyright (C) 2022  Serhiy Rozum

*/
#pragma once

#ifndef _RESULT_LIGHT_SOURCE_H
#define _RESULT_LIGHT_SOURCE_H

#include <Arduino.h>

class ResultLightSource : public Result
{

public:

  ResultLightSource(byte num_of_tests) : Result(num_of_tests) {};

  void render() override
  {
    print_k_iso();

    char buff[20];

    float speed = 1000000 * pow(2, (selected_item.value - 6) * -1);

    LongSelectionItem target_speed = Exposure::nearest_speed(speed);

    sprintf_P(buff, PSTR("  F: 8     S: %-5s"), target_speed.label);
    LCD.setCursor(0, 2);
    LCD.print(buff);
  }

  void to_web_json(JsonObject &obj) override {
    int total_ev_int = (int)selected_item.value + (int)(int8_t)Settings::EVShift.value;
    obj["ev"] = total_ev_int;
    obj["k_value"] = Settings::KValue.value ? "14.03" : "12.50";
    
    // Calculate nominal speed label using base EV only (matches LCD logic)
    float base_ev = (float)selected_item.value;
    float speed = 1000000.0f * pow(2.0f, (base_ev - 6.0f) * -1.0f);
    LongSelectionItem target_speed = Exposure::nearest_speed(speed);
    
    char label_buf[16];
    strcpy_P(label_buf, target_speed.label);
    
    // Replace LCD custom fraction glyph (\x07) with standard "1/" for the web
    String clean_label = String(label_buf);
    clean_label.replace("\x07", "1/");
    
    obj["nominal"] = clean_label;
    obj["expected_time"] = speed;
    obj["ev_setting"] = (int)selected_item.value;
  }

};

#endif

