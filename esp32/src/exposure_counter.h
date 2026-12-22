#pragma once

#ifndef _EXPOSURE_COUNTER_H
#define _EXPOSURE_COUNTER_H

#include "config.h"
#include "driver/pulse_cnt.h"
#include "hal/capture_hal.h"
#include "input_manager.h"
#include "esp_cpu.h"
#include <Arduino.h>

#define EXPOSURE_COUNTER_INTERVAL 200000L // 200 ms
#define EXPOSURE_CALIBRATION_INTERVAL 1000
#define EXPOSURE_CALIBRATION_TESTS 10

class ExposureCounter {
public:
  pcnt_unit_handle_t pcnt_unit = NULL;
  pcnt_channel_handle_t pcnt_chan = NULL;

  volatile bool calibrating = false;
  volatile bool measuring = false;

  // We use ESP32 cycle count or micros for timestamps
  volatile uint64_t timestamp = 0;
  volatile uint64_t start_timestamp = 0;

  volatile unsigned long counts = 0;
  volatile unsigned long timer_ticks;

  uint64_t first_pulse_at = 0;
  uint64_t last_pulse_at = 0;
  int prev_counts = 0;

  ExposureCounter() {};

  void init_pcnt() {
    if (pcnt_unit != NULL) return; // Already initialized

    // Hardware setup to prevent noise
    pinMode(SOCKET_B_SENSOR_PIN_1, INPUT_PULLDOWN);

    pcnt_unit_config_t unit_config = {};
    unit_config.high_limit = 32767;
    unit_config.low_limit = -1;
    // Enable ESP-IDF 32-bit hardware/ISR rollover accumulation so >32,767 Hz
    // signals never wrap silently in 16-bit PCNT registers.
    unit_config.flags.accum_count = 1;
    pcnt_new_unit(&unit_config, &pcnt_unit);

    // Watch point at high_limit is required by ESP-IDF to drive accum_count
    pcnt_unit_add_watch_point(pcnt_unit, 32767);

    pcnt_glitch_filter_config_t filter_config = {};
    filter_config.max_glitch_ns = 1000; // 1 microsecond glitch filter
    pcnt_unit_set_glitch_filter(pcnt_unit, &filter_config);

    pcnt_chan_config_t chan_config = {};
    chan_config.edge_gpio_num = SOCKET_B_SENSOR_PIN_1;
    chan_config.level_gpio_num = -1;
    pcnt_new_channel(pcnt_unit, &chan_config, &pcnt_chan);

    pcnt_channel_set_edge_action(pcnt_chan, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_HOLD);
    
    pcnt_unit_enable(pcnt_unit);
  }

  void start() {
    init_pcnt();
    // Initialize Capture HAL for high-precision timing (Continuous mode)
    Capture.init(SOCKET_B_SENSOR_PIN_1, -1, -1, -1, -1, -1, true, true);
    reset();
    pcnt_unit_clear_count(pcnt_unit);
    pcnt_unit_start(pcnt_unit);
  }

  void stop() { 
      if (pcnt_unit != NULL) {
          pcnt_unit_stop(pcnt_unit); 
      }
      measuring = false;
  }

  void reset() {
    noInterrupts();
    int current_pcnt = 0;
    if (pcnt_unit != NULL) {
      pcnt_unit_get_count(pcnt_unit, &current_pcnt);
      pcnt_unit_clear_count(pcnt_unit);
    }
    // Reset high-precision capture state
    Capture.arm();

    timestamp = micros();
    last_pulse_at = timestamp;
    counts = 0;
    prev_counts = 0; // Since we cleared the hardware count above
    prev_counts_total = 0;
    first_pulse_at = 0;
    measuring = false;
    calibrating = false;
    interrupts();
  }

  unsigned long calibrate(void (*on_progress)(uint8_t sample, uint8_t total) = nullptr) {
    unsigned long long total_counts = 0;

    for (byte i = 0; i < EXPOSURE_CALIBRATION_TESTS; i++) {
      if (on_progress) {
        on_progress(i + 1, EXPOSURE_CALIBRATION_TESTS);
      }

      reset();
      calibrating = true;

      init_pcnt();
      pcnt_unit_clear_count(pcnt_unit);
      const uint32_t start_us = micros();
      pcnt_unit_start(pcnt_unit);

      // Cooperative 1.0 s integration window: checks BTN_STOP and services
      // Web UI keepalive so the browser stays ONLINE across the 40 s calibration.
      const uint32_t target_us = (uint32_t)EXPOSURE_CALIBRATION_INTERVAL * 1000UL;
      while ((uint32_t)(micros() - start_us) < target_us) {
        InputEvent ev;
        while (InputManager::popEvent(ev)) {
          if (ev.type == InputEventType::BTN_STOP) {
            pcnt_unit_stop(pcnt_unit);
            calibrating = false;
            return 0; // Cancelled
          }
        }
        InputManager::serviceIdle();

        uint32_t elapsed_us = (uint32_t)(micros() - start_us);
        if (elapsed_us >= target_us) break;
        uint32_t remaining_us = target_us - elapsed_us;
        if (remaining_us > 12000UL) {
          delay(10);
        } else if (remaining_us > 1000UL) {
          delayMicroseconds(remaining_us - 500UL);
        }
      }

      pcnt_unit_stop(pcnt_unit);
      int current_count = 0;
      pcnt_unit_get_count(pcnt_unit, &current_count);
      calibrating = false;

      if (current_count < 0) current_count = 0;
      Serial.printf("Calibrate Test [%d]: %d counts\n", i, current_count);
      total_counts += (unsigned long long)current_count;
    }

    unsigned long final_avg = (unsigned long)(total_counts / EXPOSURE_CALIBRATION_TESTS);
    Serial.printf("Exposure Calibrated Average: %lu\n", final_avg);
    return final_avg;
  }

  bool available() {
    uint32_t current_micros = micros();

    int c = 0;
    if (pcnt_unit != NULL) {
      pcnt_unit_get_count(pcnt_unit, &c);
    }

    // Accumulate counts (flags.accum_count = 1 provides monotonic 32-bit counts)
    if (c >= prev_counts) {
      counts += (unsigned long)(c - prev_counts);
    }
    prev_counts = c;

    if (measuring) {
      // Activity detected?
      if (counts != prev_counts_total) {
        prev_counts_total = counts;
        last_pulse_at = current_micros;
        return false;
      }

      // No activity. Check for completion (200ms silence)
      if (counts > 0 &&
          (current_micros - last_pulse_at) >= EXPOSURE_COUNTER_INTERVAL) {
        measuring = false;
        return true;
      }

      return false;
    } else {
      // Not measuring yet. Start the process.
      reset();
      measuring = true;
      return false;
    }
  }

  unsigned long time() {
    // Returns integration time in microseconds using high-precision HAL
    CaptureResult res = Capture.get_result(0);
    if (!res.completed && res.start_cycles == 0) return 0;
    
    // Convert 80MHz cycles to microseconds
    if (res.end_cycles <= res.start_cycles) return 0;
    return (unsigned long)CaptureHal::to_us(res.end_cycles - res.start_cycles);
  }

private:
  unsigned long prev_counts_total = 0;
};

// Global Instance
ExposureCounter Counter;

#endif // _EXPOSURE_COUNTER_H
