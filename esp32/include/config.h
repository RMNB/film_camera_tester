/*
    Film Camera Tester
    Copyright (C) 2021  Serhiy Rozum
*/

#pragma once

#ifndef _CONFIG_H
#define _CONFIG_H

// ESP32 Platform Configuration (version defined in platformio.ini [version])
#if !defined(SRT_VERSION_MAJOR) || !defined(SRT_VERSION_MINOR) || !defined(SRT_VERSION_PATCH)
#error "SRT_VERSION_MAJOR, SRT_VERSION_MINOR, and SRT_VERSION_PATCH must be defined in platformio.ini"
#endif

#define _SRT_STR(x) #x
#define SRT_STR(x) _SRT_STR(x)
#define SRT_FIRMWARE_VERSION "Firmware v" SRT_STR(SRT_VERSION_MAJOR) "." SRT_STR(SRT_VERSION_MINOR) "." SRT_STR(SRT_VERSION_PATCH) " (ESP32)"
#define SRT_VERSION_SHORT "SRT v" SRT_STR(SRT_VERSION_MAJOR) "." SRT_STR(SRT_VERSION_MINOR) "." SRT_STR(SRT_VERSION_PATCH)

#define NOT_IN_USE 255
#define MENU_SIZE 4

// Mode names and short names (same as original)
const char ModeSimpleName[] = "Simple Shutters";
const char ModeFocalVerticalName[] = "Focal Vertical";
const char ModeFocalHorizontalName[] = "Focal Horizontal";
const char ModeLightSourceName[] = "Light Source";
const char ModeExposureName[] = "Exposure Error";
const char ModeSeriesSimpleName[] = "Series Average";
const char ModeFlashSimpleName[] = "Flash Sync Simple";
const char ModeFlashFocalName[] = "Flash Sync Focal";
const char ModeLeafEfficiencyName[] = "Leaf Efficiency";

const char ShortNameSimple[] = "Simple";
const char ShortNameFocalVertical[] = "FP Vert";
const char ShortNameFocalHorizontal[] = "FP Horiz";
const char ShortNameLight[] = "Light";
const char ShortExposure[] = "Exposure";
const char ShortNameSeries[] = "Average";
const char ShortNameFlashSimple[] = "Flash Simple";
const char ShortNameFlashFocal[] = "Flash Focal";
const char ShortNameLeafEff[] = "Leaf Eff";

// ESP32 Pins (PCB v2)
#define BUZZER_PIN 13

// Buttons (Keypad)
#define BTN_MODE_PIN 25
#define BTN_MENU_PIN 26
#define BTN_START_PIN 27
#define BTN_STOP_PIN 23

// Encoder (Keypad)
#define ENCODER_CLK_PIN 33
#define ENCODER_DA_PIN 32
#define ENCODER_SWITCH_PIN 35

// I2C LCD & Socket B I2C
#define LCD_SDA_PIN 16 // RX2
#define LCD_SCL_PIN 17 // TX2

// Socket A
#define SOCKET_A_ID_PIN 36       // VP / ADC1_CH0
#define SOCKET_A_SENSOR_PIN_1 18 // A/A
#define SOCKET_A_SENSOR_PIN_2 19 // A/B
#define SOCKET_A_SENSOR_PIN_3 21 // A/C

// Socket B
#define SOCKET_B_ID_PIN 39       // VN / ADC1_CH3
#define SOCKET_B_SENSOR_PIN_1 22 // B/A (via B/A_VD voltage divider)

// Light Unit Socket
#define LIGHT_UNIT_ID_PIN 34 // ADC1_CH6
#define LIGHT_UNIT_PIN_1 4   // Light PWM
#define LIGHT_UNIT_PIN_2 14  // Fan (FAN_3V3 -> Level shifter -> FAN_5V)

#endif
