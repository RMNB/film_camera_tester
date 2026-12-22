#include "capture_hal.h"
#include <Arduino.h>

CaptureHal *CaptureHal::instance = nullptr;
CaptureHal Capture;

static bool IRAM_ATTR cap_callback(mcpwm_cap_channel_handle_t cap,
                                   const mcpwm_capture_event_data_t *edata,
                                   void *user_ctx) {
  int ch = (int)user_ctx;
  CaptureHal::instance->handle_isr(ch, edata->cap_value, edata->cap_edge);
  return false;
}

CaptureHal::CaptureHal() { instance = this; }

void CaptureHal::init(int p0, int p1, int p2, int p3, int p4, int p5,
                      bool active_low, bool continuous) {
  if (_initialized) {
    // Check if configuration is the same, if so just arm and return
    if (_pins[0] == p0 && _pins[1] == p1 && _pins[2] == p2 && _pins[3] == p3 &&
        _pins[4] == p4 && _pins[5] == p5 && _active_low == active_low && _continuous == continuous) {
      arm();
      return;
    }
    deinit();
  }

  _pins[0] = p0;
  _pins[1] = p1;
  _pins[2] = p2;
  _pins[3] = p3;
  _pins[4] = p4;
  _pins[5] = p5;
  _active_low = active_low;
  _continuous = continuous;

  arm();

  // 1) Create capture timer
  mcpwm_capture_timer_config_t tcfg = {};
  tcfg.clk_src = MCPWM_CAPTURE_CLK_SRC_APB;
  tcfg.group_id = 0;

  ESP_ERROR_CHECK(mcpwm_new_capture_timer(&tcfg, &_timer));
  ESP_ERROR_CHECK(mcpwm_capture_timer_enable(_timer));
  ESP_ERROR_CHECK(mcpwm_capture_timer_start(_timer));

  // 2) Create capture channels
  for (int ch = 0; ch < 6; ch++) {
    if (_pins[ch] < 0) {
      _cap_ch[ch] = NULL;
      continue;
    }

    mcpwm_capture_channel_config_t ccfg = {};
    ccfg.gpio_num = _pins[ch];
    ccfg.prescale = 1;
    ccfg.flags.pos_edge = true;
    ccfg.flags.neg_edge = true;
    ccfg.flags.pull_up = false; // Custom PCB has external 10K pullups. Input-only pins 34,36,39 will error if true.

    esp_err_t err = mcpwm_new_capture_channel(_timer, &ccfg, &_cap_ch[ch]);
    if (err != ESP_OK) {
      Serial.printf("[CaptureHal] Failed to allocate capture channel %d (pin %d): %s\n", ch, _pins[ch], esp_err_to_name(err));
      _cap_ch[ch] = NULL;
      continue;
    }

    mcpwm_capture_event_callbacks_t cbs = {};
    cbs.on_cap = cap_callback;

    ESP_ERROR_CHECK(mcpwm_capture_channel_register_event_callbacks(
        _cap_ch[ch], &cbs, (void *)ch));

    ESP_ERROR_CHECK(mcpwm_capture_channel_enable(_cap_ch[ch]));
  }
  _initialized = true;
}

void CaptureHal::deinit() {
  if (!_initialized)
    return;

  for (int ch = 0; ch < 6; ch++) {
    if (_cap_ch[ch] != NULL) {
      mcpwm_capture_channel_disable(_cap_ch[ch]);
      mcpwm_del_capture_channel(_cap_ch[ch]);
      _cap_ch[ch] = NULL;
    }
  }

  if (_timer != NULL) {
    mcpwm_capture_timer_stop(_timer);
    mcpwm_capture_timer_disable(_timer);
    mcpwm_del_capture_timer(_timer);
    _timer = NULL;
  }

  _initialized = false;
}

void CaptureHal::arm() {
  for (int i = 0; i < 6; i++) {
    _start[i] = 0;
    _end[i] = 0;
    _started[i] = false;
    _finished[i] = false;
  }
}

bool CaptureHal::is_completed(int ch) { return _finished[ch]; }

bool CaptureHal::all_completed() {
  for (int i = 0; i < 6; i++) {
    if (_cap_ch[i] && !_finished[i])
      return false;
  }
  return true;
}

CaptureResult CaptureHal::get_result(int ch) {
  CaptureResult r;
  noInterrupts();
  r.start_cycles = _start[ch];
  r.end_cycles = _end[ch];
  r.completed = _finished[ch];
  interrupts();
  return r;
}

void CaptureHal::handle_isr(int ch, uint32_t value, mcpwm_capture_edge_t edge) {
  // Use hardware-latched edge polarity instead of live GPIO read (immune to ISR latency at 1/8000s)
  bool level = (edge == MCPWM_CAP_EDGE_POS);

  if (_active_low)
    level = !level;

  if (_continuous) {
    if (!level) {
      if (!_started[ch]) {
        _start[ch] = value;
        _started[ch] = true;
      }
      _end[ch] = value;
    }
  } else {
    if (!level && !_started[ch]) {
      _start[ch] = value;
      _started[ch] = true;
    } else if (level && _started[ch] && !_finished[ch]) {
      _end[ch] = value;
      _finished[ch] = true;
    }
  }
}

