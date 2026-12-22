/*

    Film Camera Tester
    ESP32 based shield for measuring shutter speeds of film cameras,
    and testing light meters accuracy.

    Copyright (C) 2021  Serhiy Rozum

*/
#define MAIN_CPP
#include <Arduino.h>

#include "async_lcd.h"
#include <Wire.h>
#include "input_manager.h"

AsyncLCD LCD(0x27, 20, 4);

#include "config.h"
#include "glyphs.h"
#include "utills.h"

#include "active_buzzer.h"
#include "exposure.h"
#include "format.h"
#include "selection_items.h"

#include "exposure_counter.h"

ActiveBuzzer Buzzer(BUZZER_PIN);

bool lastWiFiEnabled = false;

#include "device.h"
#include "light_unit.h"
#include "sensor.h"

#include "sensor_socket.h"
#include "socket.h"

#include "light_unit_socket.h"

#include "items_selector.h"

#include "result.h"
#include "results/result_exposure.h"
#include "results/result_flash_sync.h"
#include "results/result_focal.h"
#include "results/result_leaf_efficiency.h"
#include "results/result_light_source.h"
#include "results/result_simple.h"

#include "mode.h"

#include "modes/mode_exposure.h"
#include "modes/mode_flash_focal.h"
#include "modes/mode_flash_simple.h"
#include "modes/mode_focal.h"
#include "modes/mode_leaf_efficiency.h"
#include "modes/mode_light_source.h"
#include "modes/mode_simple.h"

#include "mode_manager.h"
#include "settings_menu.h"

#include "hal/capture_hal.h"
#include "wifi_handler.h"
#include "web_server_handler.h"

void notify_web_ui(bool new_measurement) {
  WebServerHandler::broadcastStatus(new_measurement);
}

void setup() {

  Serial.begin(115200);
  Serial.println("\n\n--- Starting Film Camera Tester ---");
  Serial.println("Initializing Wire...");
  Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);

  Serial.println("Initializing LCD...");
  LCD.init();
  LCD.backlight();
  Serial.println("LCD Initialized.");

  Serial.println("Initializing Settings...");
  Settings::initAll();
  Serial.println("--- Loaded Exposure Calibration ---");
  Serial.printf("  K12 (EV12): %lu Hz\n", Settings::K12Exposure.value);
  Serial.printf("  K14 (EV12): %lu Hz\n", Settings::K14Exposure.value);
  Serial.printf("  K12 Shifted (EV13): %lu Hz\n", Settings::K12ShiftedExposure.value);
  Serial.printf("  K14 Shifted (EV13): %lu Hz\n", Settings::K14ShiftedExposure.value);
  Serial.println("-----------------------------------");
  lastWiFiEnabled = Settings::WiFiEnabled.value;
  WiFiHandler::setPower(lastWiFiEnabled);
  if (lastWiFiEnabled) {
    WebServerHandler::begin();
  }

  Serial.println("Showing Welcome Screen...");
  Utills::ShowWelcomeScreen();
  delay(1000);

  Serial.println("Initializing Glyphs...");
  Glyphs::init();

  Serial.println("Initializing Buzzer...");
  Buzzer.init();

  Serial.println("Initializing InputManager...");
  InputManager::init();
  // Keep Wi-Fi and WebSocket ONLINE while blocked inside modal menus or calibrations
  InputManager::setIdleCallback([]() {
    if (lastWiFiEnabled) {
      WiFiHandler::handle();
      WebServerHandler::serviceKeepalive();
    }
  });

  Serial.println("Setup Hardware (Light Units)...");
  // Hardware Setup
  LightUnit2.register_pins(OUTPUT, OUTPUT, NOT_IN_USE); // #2 PWM

  LightSource.register_pins(LIGHT_UNIT_PIN_1, LIGHT_UNIT_PIN_2, NOT_IN_USE);
  LightSource.register_device(&LightUnit2);
  LightSource.init();

  Serial.println("Checking Light Source...");
  LightSource.detect();

  Serial.println("Registering Socket A Sensors...");
  // Socket A Sensors
  Sensor1.register_pins(INPUT, INPUT, INPUT);           // #1 V1
  Sensor2.register_pins(INPUT, INPUT, INPUT);           // #1 V2
  Sensor4.register_pins(NOT_IN_USE, INPUT, NOT_IN_USE); // #2 Dot
  Sensor5.register_pins(NOT_IN_USE, INPUT, OUTPUT);     // #3 Laser

  Serial.println("Registering Socket B Sensors...");
  // Socket B Sensors
  Sensor6.register_pins(INPUT, NOT_IN_USE, NOT_IN_USE); // #6 Exposure
  Sensor7.register_pins(INPUT, NOT_IN_USE, NOT_IN_USE); // #7 Flash

  SocketA.register_pins(SOCKET_A_SENSOR_PIN_1, SOCKET_A_SENSOR_PIN_2,
                        SOCKET_A_SENSOR_PIN_3);
  SocketA.register_device(&Sensor1);
  SocketA.register_device(&Sensor2);
  SocketA.register_device(&Sensor4);
  SocketA.register_device(&Sensor5);
  SocketA.init();

  SocketB.register_pins(SOCKET_B_SENSOR_PIN_1, NOT_IN_USE, NOT_IN_USE);
  SocketB.register_device(&Sensor6);
  SocketB.register_device(&Sensor7);
  SocketB.init();

  Serial.println("Initializing Mode Manager...");
  ModeMgr.init();

  Serial.println("Setup Complete. Clearing LCD...");
  LCD.clear();
  Serial.println("Entering Main Loop.");
}

void loop() {
  if (ModeMgr.is_runing()) {
    InputEvent input_event;
    while (InputManager::popEvent(input_event)) {
      if (input_event.type == InputEventType::BTN_STOP) {
        ModeMgr.stop();
        break;
      } else if (input_event.type == InputEventType::ENC_CW) {
        if (Settings::ScrollDirection.value == 1) {
          ModeMgr.selector_prev();
        } else {
          ModeMgr.selector_next();
        }
      } else if (input_event.type == InputEventType::ENC_CCW) {
        if (Settings::ScrollDirection.value == 1) {
          ModeMgr.selector_next();
        } else {
          ModeMgr.selector_prev();
        }
      }
      // Discard BTN_START, BTN_MENU, BTN_MODE while running
    }

    if (ModeMgr.is_runing()) {
      if (ModeMgr.is_ready()) {
        ModeMgr.run();
      } else {
        ModeMgr.emergency_stop();
      }
    }
  } else {
    // Check hot-swappable sockets status when idle
    SocketA.update();
    SocketB.update();

    InputEvent input_event;
    while (InputManager::popEvent(input_event)) {
      switch (input_event.type) {
        case InputEventType::ENC_CW:
          if (Settings::ScrollDirection.value == 1) {
            ModeMgr.selector_prev();
          } else {
            ModeMgr.selector_next();
          }
          break;

        case InputEventType::ENC_CCW:
          if (Settings::ScrollDirection.value == 1) {
            ModeMgr.selector_next();
          } else {
            ModeMgr.selector_prev();
          }
          break;

        case InputEventType::BTN_MODE:
          g_next_menu = MenuTarget::MODE_MENU;
          while (g_next_menu != MenuTarget::NONE) {
            MenuTarget target = g_next_menu;
            g_next_menu = MenuTarget::NONE;
            if (target == MenuTarget::MODE_MENU) {
              ModeMgr.select();
            } else if (target == MenuTarget::SETTINGS_MENU) {
              Menu.select();
              ModeMgr.reload();
            }
          }
          break;

        case InputEventType::BTN_MENU:
          g_next_menu = MenuTarget::SETTINGS_MENU;
          while (g_next_menu != MenuTarget::NONE) {
            MenuTarget target = g_next_menu;
            g_next_menu = MenuTarget::NONE;
            if (target == MenuTarget::SETTINGS_MENU) {
              Menu.select();
              ModeMgr.reload();
            } else if (target == MenuTarget::MODE_MENU) {
              ModeMgr.select();
            }
          }
          break;

        case InputEventType::BTN_START:
          ModeMgr.start();
          break;

        case InputEventType::BTN_HOLD_CALIB:
          ModeMgr.calibrate();
          break;

        default:
          break;
      }
    }
  }

  ModeMgr.update(); // Print

  // WiFi Power Toggle Logic
  if (Settings::WiFiEnabled.value != lastWiFiEnabled) {
    lastWiFiEnabled = Settings::WiFiEnabled.value;
    if (lastWiFiEnabled) {
      WiFiHandler::setPower(true);
      WebServerHandler::begin();
    } else {
      WebServerHandler::end();
      WiFiHandler::setPower(false);
    }
  }

  if (Settings::WiFiEnabled.value) {
    WiFiHandler::handle();
    WebServerHandler::loop();
  }
}