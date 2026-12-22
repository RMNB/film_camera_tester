#pragma once
#include "driver/mcpwm_cap.h"
#include "hal/gpio_ll.h"
#include <Arduino.h>

// A single channel capture result
struct CaptureResult {
  uint32_t start_cycles;
  uint32_t end_cycles;
  bool completed;
};

class CaptureHal {
public:
  static CaptureHal *instance;
  CaptureHal();

  // pins0-2 => unit0 CAP0-2
  // pins3-5 => unit1 CAP0-2
  void init(int p0 = -1, int p1 = -1, int p2 = -1, int p3 = -1, int p4 = -1,
            int p5 = -1, bool active_low = false, bool continuous = false);

  void deinit();
  bool is_completed(int ch);
  bool all_completed();
  CaptureResult get_result(int ch);

  // Converts APB 80MHz cycles to microseconds
  static float to_us(uint32_t cycles) { return cycles / 80.0f; }
  static uint32_t to_half_us(uint32_t cycles) { return cycles / 40; }

private:
  int _pins[6];
  bool _active_low;
  bool _continuous = false;
  bool _initialized = false;

  volatile uint32_t _start[6];
  volatile uint32_t _end[6];
  volatile bool _started[6];
  volatile bool _finished[6];

  mcpwm_cap_channel_handle_t _cap_ch[6];
  mcpwm_cap_timer_handle_t _timer = NULL;

public:
  void arm();
  void IRAM_ATTR handle_isr(int ch, uint32_t value, mcpwm_capture_edge_t edge);
};

// Global instance
extern CaptureHal Capture;

