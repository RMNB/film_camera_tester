#pragma once

#ifndef _LIGHT_UNIT_SOCKET_H
#define _LIGHT_UNIT_SOCKET_H

#include "socket.h"
#include "config.h"
#include "light_unit.h"
#include "settings.h"
#include <Arduino.h>
#include <esp32-hal-ledc.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <freertos/timers.h>

class LightUnitSocket : public Socket {
private:
  static constexpr uint16_t STAGGER_MS = 200;

  enum class PendingAction : uint8_t {
    NONE = 0,
    LIGHT_ON,
    RAW_PWM,
    SET_EV,
    FAN_OFF
  };

  uint32_t _current_freq = 0;
  uint8_t _current_bits = 0;

  TimerHandle_t _stagger_timer = nullptr;
  SemaphoreHandle_t _hw_mutex = nullptr;
  portMUX_TYPE _mux = portMUX_INITIALIZER_UNLOCKED;

  PendingAction _pending = PendingAction::NONE;
  TickType_t _min_fire_tick = 0;
  uint32_t _pending_freq = 0;
  uint32_t _pending_duty = 0;
  uint8_t _pending_bits = 0;
  byte _pending_k = 0;
  byte _pending_ev = 0;

  void ensureSync() {
    if (!_hw_mutex) {
      _hw_mutex = xSemaphoreCreateMutex();
    }
    if (!_stagger_timer) {
      _stagger_timer = xTimerCreate("LightStagger", pdMS_TO_TICKS(STAGGER_MS), pdFALSE, this, staggerCallback);
    }
  }

  static void staggerCallback(TimerHandle_t xTimer) {
    LightUnitSocket *self = static_cast<LightUnitSocket *>(pvTimerGetTimerID(xTimer));
    if (self) {
      self->onStaggerTimer();
    }
  }

  void cancelPending() {
    portENTER_CRITICAL(&_mux);
    _pending = PendingAction::NONE;
    portEXIT_CRITICAL(&_mux);
    if (_stagger_timer) {
      xTimerStop(_stagger_timer, 0);
    }
  }

  void schedulePending(PendingAction action) {
    ensureSync();
    TickType_t ticks = pdMS_TO_TICKS(STAGGER_MS);
    if (ticks == 0) ticks = 1;

    portENTER_CRITICAL(&_mux);
    _pending = action;
    _min_fire_tick = xTaskGetTickCount() + ticks - 1;
    portEXIT_CRITICAL(&_mux);

    if (_stagger_timer) {
      xTimerChangePeriod(_stagger_timer, ticks, 0);
    }
  }

  void onStaggerTimer() {
    TickType_t now = xTaskGetTickCount();
    PendingAction action = PendingAction::NONE;
    uint32_t freq = 0;
    uint32_t duty = 0;
    uint8_t bits = 0;
    byte k = 0;
    byte ev = 0;

    portENTER_CRITICAL(&_mux);
    if (_pending == PendingAction::NONE || (int32_t)(now - _min_fire_tick) < 0) {
      portEXIT_CRITICAL(&_mux);
      return;
    }
    action = _pending;
    _pending = PendingAction::NONE;
    freq = _pending_freq;
    duty = _pending_duty;
    bits = _pending_bits;
    k = _pending_k;
    ev = _pending_ev;
    portEXIT_CRITICAL(&_mux);

    switch (action) {
      case PendingAction::LIGHT_ON:
        applyLightOn();
        break;
      case PendingAction::RAW_PWM:
        applyRawPWM(freq, duty, bits);
        break;
      case PendingAction::SET_EV:
        applyEV(k, ev);
        break;
      case PendingAction::FAN_OFF:
        applyFanOff();
        break;
      default:
        break;
    }
  }

  void applyLightOn() {
    if (_pins[0] == NOT_IN_USE) return;
    ensureSync();
    if (_hw_mutex) xSemaphoreTake(_hw_mutex, portMAX_DELAY);
    // Disable PWM and use full digital HIGH for stable DC (reduces noise)
    ledcDetach(_pins[0]);
    _current_freq = 0;
    _current_bits = 0;
    pinMode(_pins[0], OUTPUT);
    digitalWrite(_pins[0], HIGH);
    if (_hw_mutex) xSemaphoreGive(_hw_mutex);
  }

  void applyLightOff() {
    if (_pins[0] == NOT_IN_USE) return;
    ensureSync();
    if (_hw_mutex) xSemaphoreTake(_hw_mutex, portMAX_DELAY);
    ledcDetach(_pins[0]);
    _current_freq = 0;
    _current_bits = 0;
    pinMode(_pins[0], OUTPUT);
    digitalWrite(_pins[0], LOW);
    if (_hw_mutex) xSemaphoreGive(_hw_mutex);
  }

  void applyFanOn() {
    if (!connected()) return;
    ensureSync();
    if (_hw_mutex) xSemaphoreTake(_hw_mutex, portMAX_DELAY);
    setPin(1, HIGH);
    if (_hw_mutex) xSemaphoreGive(_hw_mutex);
  }

  void applyFanOff() {
    if (!connected()) return;
    ensureSync();
    if (_hw_mutex) xSemaphoreTake(_hw_mutex, portMAX_DELAY);
    setPin(1, LOW);
    if (_hw_mutex) xSemaphoreGive(_hw_mutex);
  }

  void applyEV(byte k, byte selected_ev) {
    if (!connected() || device_id() != DeviceID::LIGHT_UNIT_2 || _pins[0] == NOT_IN_USE || (selected_ev + 1) >= LIGHT_UNIT_TABLE_SIZE)
      return;

    LEDCPWM pwm;
    if (k == 0) {
      pwm = Settings::K12LEDC.value.stops[selected_ev + 1];
    } else {
      pwm = Settings::K14LEDC.value.stops[selected_ev + 1];
    }

    ensureSync();
    if (_hw_mutex) xSemaphoreTake(_hw_mutex, portMAX_DELAY);
    if (pwm.bits != _current_bits) {
      ledcAttach(_pins[0], pwm.freq, pwm.bits);
      _current_bits = pwm.bits;
      _current_freq = pwm.freq;
    } else if (pwm.freq != _current_freq) {
      ledcChangeFrequency(_pins[0], pwm.freq, _current_bits);
      _current_freq = pwm.freq;
    }
    ledcWrite(_pins[0], pwm.duty);
    if (_hw_mutex) xSemaphoreGive(_hw_mutex);
  }

  bool applyRawPWM(uint32_t freq, uint32_t duty, uint8_t bits) {
    if (!connected() || _pins[0] == NOT_IN_USE || freq == 0 || bits == 0 || bits > 20) {
      applyLightOff();
      return false;
    }
    // Simplistic check for APB clock limits
    if (freq > (80000000ULL / (1ULL << bits))) {
      applyLightOff();
      return false;
    }

    ensureSync();
    if (_hw_mutex) xSemaphoreTake(_hw_mutex, portMAX_DELAY);
    bool ok = true;
    if (bits != _current_bits) {
      uint32_t actual = ledcAttach(_pins[0], freq, bits);
      if (actual == 0) {
        ok = false;
      } else {
        _current_bits = bits;
        _current_freq = actual;
      }
    } else if (freq != _current_freq) {
      uint32_t actual = ledcChangeFrequency(_pins[0], freq, _current_bits);
      if (actual == 0) {
        ok = false;
      } else {
        _current_freq = actual;
      }
    }
    if (ok) {
      ledcWrite(_pins[0], duty);
    }
    if (_hw_mutex) xSemaphoreGive(_hw_mutex);

    if (!ok) {
      applyLightOff();
    }
    return ok;
  }

public:
  LightUnitSocket(SocketID id, uint8_t id_pin) : Socket(id, id_pin) {};

  LightUnit *unit() {
    return (connected()) ? static_cast<LightUnit *>(_device) : nullptr;
  }

  // Returns true while the 200 ms fan->LED spin-up stagger is still pending
  bool isStarting() {
    portENTER_CRITICAL(&_mux);
    bool starting = (_pending == PendingAction::LIGHT_ON ||
                     _pending == PendingAction::RAW_PWM ||
                     _pending == PendingAction::SET_EV);
    portEXIT_CRITICAL(&_mux);
    return starting;
  }

  // Non-blocking 200 ms stagger: fan ON immediately, DC LED ON after 200 ms
  void on() {
    if (!connected()) return;
    applyFanOn();
    schedulePending(PendingAction::LIGHT_ON);
  }

  // Non-blocking 200 ms stagger: fan ON immediately, raw PWM LED ON after 200 ms
  void onRawPWM(uint32_t freq, uint32_t duty, uint8_t bits) {
    if (!connected()) return;
    applyFanOn();
    portENTER_CRITICAL(&_mux);
    _pending_freq = freq;
    _pending_duty = duty;
    _pending_bits = bits;
    portEXIT_CRITICAL(&_mux);
    schedulePending(PendingAction::RAW_PWM);
  }

  // Non-blocking 200 ms stagger: fan ON immediately, calibrated EV LED ON after 200 ms
  void onEV(byte k, byte selected_ev) {
    if (!connected()) return;
    applyFanOn();
    portENTER_CRITICAL(&_mux);
    _pending_k = k;
    _pending_ev = selected_ev;
    portEXIT_CRITICAL(&_mux);
    schedulePending(PendingAction::SET_EV);
  }

  // Non-blocking 200 ms stagger: LED OFF immediately (cancelling any pending ON), fan OFF after 200 ms
  void off() {
    if (!connected()) return;
    cancelPending();
    applyLightOff();
    schedulePending(PendingAction::FAN_OFF);
  }

  void setEV(byte k, byte selected_ev) {
    // If fan spin-up stagger for SET_EV is still in progress, update target EV without breaking the stagger
    bool deferred_updated = false;
    portENTER_CRITICAL(&_mux);
    if (_pending == PendingAction::SET_EV) {
      _pending_k = k;
      _pending_ev = selected_ev;
      deferred_updated = true;
    }
    portEXIT_CRITICAL(&_mux);
    if (deferred_updated) return;

    cancelPending();
    applyEV(k, selected_ev);
  }

  bool setRawPWM(uint32_t freq, uint32_t duty, uint8_t bits) {
    cancelPending();
    return applyRawPWM(freq, duty, bits);
  }

  void lightOn() {
    cancelPending();
    applyLightOn();
  }

  void lightOff() {
    cancelPending();
    applyLightOff();
  }

  void fanOn() {
    // Cancel any pending delayed fan-off so the fan stays on
    bool cancel_fan_off = false;
    portENTER_CRITICAL(&_mux);
    if (_pending == PendingAction::FAN_OFF) {
      _pending = PendingAction::NONE;
      cancel_fan_off = true;
    }
    portEXIT_CRITICAL(&_mux);
    if (cancel_fan_off && _stagger_timer) {
      xTimerStop(_stagger_timer, 0);
    }
    applyFanOn();
  }

  void fanOff() {
    cancelPending();
    applyFanOff();
  }

  void set_pins() {
    Socket::set_pins();
    ensureSync();
  };
};

LightUnitSocket LightSource = {SocketID::LIGHT_UNIT, LIGHT_UNIT_ID_PIN};

#endif
