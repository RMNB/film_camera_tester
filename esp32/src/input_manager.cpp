#include "input_manager.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <freertos/timers.h>

#define DIR_NONE 0x00
#define DIR_CW   0x10
#define DIR_CCW  0x20

#define R_START     0x0
#define R_CW_FINAL  0x1
#define R_CW_BEGIN  0x2
#define R_CW_NEXT   0x3
#define R_CCW_BEGIN 0x4
#define R_CCW_FINAL 0x5
#define R_CCW_NEXT  0x6

// Buxtronix 16-state Gray-code transition table for Full-Step detent encoders
static const uint8_t ttable[7][4] = {
  // R_START: (CLK=0,DT=0), (CLK=0,DT=1), (CLK=1,DT=0), (CLK=1,DT=1)
  {R_START,    R_CW_BEGIN,  R_CCW_BEGIN, R_START},
  // R_CW_FINAL
  {R_CW_NEXT,  R_START,     R_CW_FINAL,  R_START | DIR_CW},
  // R_CW_BEGIN
  {R_CW_NEXT,  R_CW_BEGIN,  R_START,     R_START},
  // R_CW_NEXT
  {R_CW_NEXT,  R_CW_BEGIN,  R_CW_FINAL,  R_START},
  // R_CCW_BEGIN
  {R_CCW_NEXT, R_START,     R_CCW_BEGIN, R_START},
  // R_CCW_FINAL
  {R_CCW_NEXT, R_CCW_FINAL, R_START,     R_START | DIR_CCW},
  // R_CCW_NEXT
  {R_CCW_NEXT, R_CCW_FINAL, R_CCW_BEGIN, R_START},
};

MenuTarget g_next_menu = MenuTarget::NONE;

static QueueHandle_t s_input_queue = nullptr;
static volatile uint8_t s_enc_state = R_START;
static InputManager::IdleCallback s_idle_callback = nullptr;
static uint32_t s_last_idle_ms = 0;
static bool s_in_idle = false;

// Timer & tracking for holding encoder switch for 3 sec (calibration)
static TimerHandle_t s_hold_timer = nullptr;
static volatile bool s_calib_fired = false;
static volatile uint32_t s_last_btn_time[5] = {0, 0, 0, 0, 0}; // Start, Stop, Mode, Menu, SW

static void hold_timer_callback(TimerHandle_t xTimer) {
  if (digitalRead(ENCODER_SWITCH_PIN) == LOW) {
    s_calib_fired = true;
    InputManager::pushEvent(InputEventType::BTN_HOLD_CALIB);
  }
}

// ----------------- ISR Handlers -----------------

static void IRAM_ATTR encoder_isr() {
  uint8_t pinstate = (gpio_get_level((gpio_num_t)ENCODER_CLK_PIN) << 1) | gpio_get_level((gpio_num_t)ENCODER_DA_PIN);
  uint8_t state_idx = s_enc_state & 0x0F;
  if (state_idx >= 7) state_idx = R_START;
  s_enc_state = ttable[state_idx][pinstate];

  uint8_t dir = s_enc_state & 0x30;
  if (dir == DIR_CW) {
    InputManager::pushEventFromISR(InputEventType::ENC_CCW);
  } else if (dir == DIR_CCW) {
    InputManager::pushEventFromISR(InputEventType::ENC_CW);
  }
}

static void IRAM_ATTR enc_sw_isr() {
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  if (gpio_get_level((gpio_num_t)ENCODER_SWITCH_PIN) == 0) {
    // Pressed down
    s_calib_fired = false;
    if (s_hold_timer) {
      xTimerStartFromISR(s_hold_timer, &xHigherPriorityTaskWoken);
    }
  } else {
    // Released
    if (s_hold_timer) {
      xTimerStopFromISR(s_hold_timer, &xHigherPriorityTaskWoken);
    }
    if (!s_calib_fired) {
      uint32_t now = millis();
      if (now - s_last_btn_time[4] > 25) {
        s_last_btn_time[4] = now;
        InputManager::pushEventFromISR(InputEventType::BTN_ENCODER);
      }
    }
  }
  if (xHigherPriorityTaskWoken) {
    portYIELD_FROM_ISR();
  }
}

static void IRAM_ATTR start_btn_isr() {
  uint32_t now = millis();
  if (now - s_last_btn_time[0] > 25) {
    if (gpio_get_level((gpio_num_t)BTN_START_PIN) == 0) {
      s_last_btn_time[0] = now;
      InputManager::pushEventFromISR(InputEventType::BTN_START);
    }
  }
}

static void IRAM_ATTR stop_btn_isr() {
  uint32_t now = millis();
  if (now - s_last_btn_time[1] > 25) {
    if (gpio_get_level((gpio_num_t)BTN_STOP_PIN) == 0) {
      s_last_btn_time[1] = now;
      InputManager::pushEventFromISR(InputEventType::BTN_STOP);
    }
  }
}

static void IRAM_ATTR mode_btn_isr() {
  uint32_t now = millis();
  if (now - s_last_btn_time[2] > 25) {
    if (gpio_get_level((gpio_num_t)BTN_MODE_PIN) == 0) {
      s_last_btn_time[2] = now;
      InputManager::pushEventFromISR(InputEventType::BTN_MODE);
    }
  }
}

static void IRAM_ATTR menu_btn_isr() {
  uint32_t now = millis();
  if (now - s_last_btn_time[3] > 25) {
    if (gpio_get_level((gpio_num_t)BTN_MENU_PIN) == 0) {
      s_last_btn_time[3] = now;
      InputManager::pushEventFromISR(InputEventType::BTN_MENU);
    }
  }
}

// ----------------- Public API -----------------

void InputManager::init() {
  if (!s_input_queue) {
    s_input_queue = xQueueCreate(16, sizeof(InputEvent));
  }

  if (!s_hold_timer) {
    s_hold_timer = xTimerCreate("EncHoldTimer", pdMS_TO_TICKS(3000), pdFALSE, nullptr, hold_timer_callback);
  }

  pinMode(ENCODER_CLK_PIN, INPUT_PULLUP);
  pinMode(ENCODER_DA_PIN, INPUT_PULLUP);
  pinMode(ENCODER_SWITCH_PIN, INPUT_PULLUP);

  pinMode(BTN_START_PIN, INPUT_PULLUP);
  pinMode(BTN_STOP_PIN, INPUT_PULLUP);
  pinMode(BTN_MODE_PIN, INPUT_PULLUP);
  pinMode(BTN_MENU_PIN, INPUT_PULLUP);

  s_enc_state = (digitalRead(ENCODER_CLK_PIN) << 1) | digitalRead(ENCODER_DA_PIN);

  start();
}

void InputManager::start() {
  attachInterrupt(digitalPinToInterrupt(ENCODER_CLK_PIN), encoder_isr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_DA_PIN), encoder_isr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_SWITCH_PIN), enc_sw_isr, CHANGE);

  attachInterrupt(digitalPinToInterrupt(BTN_START_PIN), start_btn_isr, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_STOP_PIN), stop_btn_isr, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_MODE_PIN), mode_btn_isr, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN_MENU_PIN), menu_btn_isr, FALLING);
}

void InputManager::stop() {
  detachInterrupt(digitalPinToInterrupt(ENCODER_CLK_PIN));
  detachInterrupt(digitalPinToInterrupt(ENCODER_DA_PIN));
  detachInterrupt(digitalPinToInterrupt(ENCODER_SWITCH_PIN));

  detachInterrupt(digitalPinToInterrupt(BTN_START_PIN));
  detachInterrupt(digitalPinToInterrupt(BTN_STOP_PIN));
  detachInterrupt(digitalPinToInterrupt(BTN_MODE_PIN));
  detachInterrupt(digitalPinToInterrupt(BTN_MENU_PIN));
}

void InputManager::setIdleCallback(IdleCallback cb) {
  s_idle_callback = cb;
  s_last_idle_ms = millis();
}

void InputManager::serviceIdle() {
  if (!s_idle_callback || s_in_idle) return;
  uint32_t now = millis();
  if (now - s_last_idle_ms >= 200) {
    s_last_idle_ms = now;
    s_in_idle = true;
    s_idle_callback();
    s_in_idle = false;
  }
}

bool InputManager::waitForEvent(InputEvent &event, TickType_t timeout) {
  if (!s_input_queue) return false;

  // Fast path for non-blocking poll (popEvent)
  if (timeout == 0) {
    return (xQueueReceive(s_input_queue, &event, 0) == pdTRUE);
  }

  // Sleep in 200 ms FreeRTOS slices (~0% CPU) so modal menus still service
  // Wi-Fi/WebSocket keepalives and remain ONLINE in the Web UI.
  const TickType_t SLICE_TICKS = pdMS_TO_TICKS(200);
  const TickType_t start = xTaskGetTickCount();

  for (;;) {
    TickType_t wait_ticks = (SLICE_TICKS > 0) ? SLICE_TICKS : 1;
    if (timeout != portMAX_DELAY) {
      TickType_t elapsed = xTaskGetTickCount() - start;
      if (elapsed >= timeout) {
        serviceIdle();
        return false;
      }
      TickType_t remaining = timeout - elapsed;
      if (remaining < wait_ticks) {
        wait_ticks = remaining;
      }
    }

    if (xQueueReceive(s_input_queue, &event, wait_ticks) == pdTRUE) {
      serviceIdle(); // Prevent keepalive starvation during continuous scrolling
      return true;
    }

    serviceIdle();
  }
}

bool InputManager::popEvent(InputEvent &event) {
  return waitForEvent(event, 0);
}

void InputManager::flush() {
  if (s_input_queue) {
    xQueueReset(s_input_queue);
  }
}

void InputManager::pushEventFromISR(InputEventType type) {
  if (!s_input_queue) return;
  InputEvent input_event = {type, (uint32_t)millis()};
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  xQueueSendFromISR(s_input_queue, &input_event, &xHigherPriorityTaskWoken);
  if (xHigherPriorityTaskWoken) {
    portYIELD_FROM_ISR();
  }
}

void InputManager::pushEvent(InputEventType type) {
  if (!s_input_queue) return;
  InputEvent input_event = {type, (uint32_t)millis()};
  xQueueSend(s_input_queue, &input_event, 0);
}

bool InputManager::isButtonPressed(uint8_t pin) {
  return (digitalRead(pin) == LOW);
}

