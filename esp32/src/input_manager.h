#pragma once

#include <Arduino.h>
#include "config.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

enum class InputEventType : uint8_t {
  NONE = 0,
  ENC_CW,
  ENC_CCW,
  BTN_ENCODER,
  BTN_START,
  BTN_STOP,
  BTN_MODE,
  BTN_MENU,
  BTN_HOLD_CALIB
};

struct InputEvent {
  InputEventType type;
  uint32_t timestamp;
};

enum class MenuTarget : uint8_t {
  NONE = 0,
  SETTINGS_MENU,
  MODE_MENU
};
extern MenuTarget g_next_menu;

class InputManager {
public:
  using IdleCallback = void (*)();

  static void init();
  static void start();
  static void stop();

  // Register a background callback serviced periodically (~200 ms) during
  // blocking waitForEvent() calls (e.g., to keep Wi-Fi/WebSocket ONLINE in menus)
  static void setIdleCallback(IdleCallback cb);

  // Throttled (>= 200 ms) invocation of the registered idle callback
  static void serviceIdle();

  // Suspends task in FreeRTOS sleep (0% CPU) until an event arrives
  static bool waitForEvent(InputEvent &event, TickType_t timeout = portMAX_DELAY);

  // Non-blocking check for events
  static bool popEvent(InputEvent &event);

  // Clear all pending events in the queue
  static void flush();

  // Push an event (ISR-safe)
  static void pushEventFromISR(InputEventType type);
  static void pushEvent(InputEventType type);

  // Direct physical pin reading
  static bool isButtonPressed(uint8_t pin);
};

