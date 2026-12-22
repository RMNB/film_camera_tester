/*
    Active Buzzer class
    - non-blocking FreeRTOS timer-driven beep patterns
    - works inside loop() and while blocked in modal menus

    Used for user feedback.

    Example:
    Buzzer.init();
    Buzzer.beep();
*/

#pragma once

#ifndef _ACTIVE_BUZZER_H
#define _ACTIVE_BUZZER_H

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/timers.h>

#include "settings.h"

class ActiveBuzzer
{
private:
    struct BuzzerStep
    {
        uint16_t duration_ms;
        uint8_t level;
    };

    static constexpr uint8_t MAX_STEPS = 6;

    const byte pin;
    TimerHandle_t _timer = nullptr;
    portMUX_TYPE _mux = portMUX_INITIALIZER_UNLOCKED;

    BuzzerStep _steps[MAX_STEPS] = {};
    uint8_t _step_count = 0;
    uint8_t _step_idx = 0;
    bool _active = false;
    TickType_t _min_fire_tick = 0;

    static void timerCallback(TimerHandle_t xTimer)
    {
        ActiveBuzzer *self = static_cast<ActiveBuzzer *>(pvTimerGetTimerID(xTimer));
        if (self)
        {
            self->onTimer();
        }
    }

    void onTimer()
    {
        TickType_t now = xTaskGetTickCount();
        uint8_t next_level = LOW;
        uint16_t next_duration = 0;
        bool has_next = false;

        portENTER_CRITICAL(&_mux);
        if (!_active)
        {
            portEXIT_CRITICAL(&_mux);
            return;
        }
        // Ignore stale callback if a newer pattern just preempted the previous timer
        if ((int32_t)(now - _min_fire_tick) < 0)
        {
            portEXIT_CRITICAL(&_mux);
            return;
        }

        _step_idx++;
        if (_step_idx < _step_count && enabled())
        {
            next_level = _steps[_step_idx].level;
            next_duration = _steps[_step_idx].duration_ms;
            TickType_t ticks = pdMS_TO_TICKS(next_duration);
            if (ticks == 0) ticks = 1;
            _min_fire_tick = now + ticks - 1;
            has_next = true;
        }
        else
        {
            _active = false;
            _step_count = 0;
            _step_idx = 0;
            next_level = LOW;
        }
        portEXIT_CRITICAL(&_mux);

        digitalWrite(pin, next_level);

        if (has_next && _timer)
        {
            TickType_t ticks = pdMS_TO_TICKS(next_duration);
            if (ticks == 0) ticks = 1;
            xTimerChangePeriod(_timer, ticks, 0);
        }
    }

    void playPattern(const BuzzerStep *pattern, uint8_t count)
    {
        if (!enabled() || pattern == nullptr || count == 0)
        {
            stop();
            return;
        }

        if (!_timer)
        {
            init();
        }

        if (count > MAX_STEPS)
        {
            count = MAX_STEPS;
        }

        uint16_t first_duration = pattern[0].duration_ms;
        uint8_t first_level = pattern[0].level;
        TickType_t ticks = pdMS_TO_TICKS(first_duration);
        if (ticks == 0) ticks = 1;

        portENTER_CRITICAL(&_mux);
        for (uint8_t i = 0; i < count; i++)
        {
            _steps[i] = pattern[i];
        }
        _step_count = count;
        _step_idx = 0;
        _active = true;
        _min_fire_tick = xTaskGetTickCount() + ticks - 1;
        portEXIT_CRITICAL(&_mux);

        digitalWrite(pin, first_level);

        if (_timer)
        {
            xTimerChangePeriod(_timer, ticks, 0);
        }
    }

public:
    explicit ActiveBuzzer(byte pin) : pin(pin) {}

    void init()
    {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
        if (!_timer)
        {
            _timer = xTimerCreate("BuzzerTmr", pdMS_TO_TICKS(100), pdFALSE, this, timerCallback);
        }
    }

    bool enabled()
    {
        return (bool)Settings::Sound.value;
    }

    void stop()
    {
        portENTER_CRITICAL(&_mux);
        _active = false;
        _step_count = 0;
        _step_idx = 0;
        portEXIT_CRITICAL(&_mux);

        digitalWrite(pin, LOW);
        if (_timer)
        {
            xTimerStop(_timer, 0);
        }
    }

    // More like natural Beep
    void beep(uint16_t duration = 100)
    {
        const BuzzerStep steps[] = {
            {duration, HIGH},
        };
        playPattern(steps, 1);
    }

    // Double buzz, sounds like Confirmation
    void bebeep()
    {
        static const BuzzerStep steps[] = {
            {70, HIGH},
            {100, LOW},
            {50, HIGH},
        };
        playPattern(steps, 3);
    }

    // Error
    void error()
    {
        static const BuzzerStep steps[] = {
            {250, HIGH},
            {250, LOW},
            {200, HIGH},
        };
        playPattern(steps, 3);
    }

    // Loud alarm sound
    void alarm()
    {
        static const BuzzerStep steps[] = {
            {250, HIGH},
            {300, LOW},
            {250, HIGH},
            {300, LOW},
            {250, HIGH},
        };
        playPattern(steps, 5);
    }
};

#endif
