/*
    Film Camera Tester
    Copyright (C) 2021  Serhiy Rozum
    Custom Glyphs
*/

#pragma once

#include <Arduino.h>
#include "config.h"

enum class Glyph : uint8_t
{
    NONE = 32,
    DOT = 1,
    LASER = 213,
    FOCAL = 2,
    FLASH = 3,
    PLUSONE = 4,
    EXPOSURE = 42,
    ARR_RIGHT = 126,
    SPEED = 7,
};

namespace Glyphs
{

    const PROGMEM uint8_t DOT[8] = {0b00000, 0b00000, 0b00100, 0b01110, 0b00100, 0b00000, 0b00000, 0b00000};
    const PROGMEM uint8_t FOCAL[8] = {0b00000, 0b00001, 0b00000, 0b00100, 0b00000, 0b10000, 0b00000, 0b00000};
    const PROGMEM uint8_t FLASH[8] = {0b00011, 0b00110, 0b01100, 0b11111, 0b00010, 0b00100, 0b01000, 0b00000};
    const PROGMEM uint8_t PLUSONE[8] = { 0b01001, 0b11101, 0b01001, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000};
    const PROGMEM uint8_t SPEED[8] = {0b01000, 0b11000, 0b01001, 0b01010, 0b00100, 0b01000, 0b10000, 0b00000};

    void createGlyph(Glyph id, const uint8_t *bitmap)
    {
        uint8_t data[8];
        memcpy_P(&data, bitmap, 8);
        LCD.createChar((uint8_t)id, data);
    }

    void init()
    {
        createGlyph(Glyph::DOT, DOT);               // small plus at center, Dot Sensor
        createGlyph(Glyph::FOCAL, FOCAL);           // small diagonal dots, Diagonal Sensor V2
        createGlyph(Glyph::FLASH, FLASH);           // flash
        createGlyph(Glyph::PLUSONE, PLUSONE);       // +1
        createGlyph(Glyph::SPEED, SPEED);           // Dot in circle, leaf shutter mode
    }

}
