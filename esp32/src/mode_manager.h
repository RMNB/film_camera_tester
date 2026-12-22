/*

    Mode Manager

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _MODE_MANAGER_H
#define _MODE_MANAGER_H

#include <Arduino.h>
#include "config.h"

enum class ModeID : uint8_t
{
    Simple,
    FocalVertical,
    FocalHorizontal,
    LightSource,
    Exposure,
    SeriesSimple,
    FlashSimple,
    FlashFocal,
    LeafEfficiency,
};

// Requirements (Shared)
static Mode::Requirement SimpleRequirements[] = {
    {SocketID::A, DeviceID::SENSOR_DOT},
    {SocketID::A, DeviceID::SENSOR_LASER},
    {SocketID::A, DeviceID::SENSOR_FP1},
    {SocketID::A, DeviceID::SENSOR_FP2},
};

static Mode::Requirement FocalRequirements[] = {
    {SocketID::A, DeviceID::SENSOR_FP1},
    {SocketID::A, DeviceID::SENSOR_FP2},
};

static Mode::Requirement FlashSimpleRequirements[] = {
    {SocketID::A, DeviceID::SENSOR_DOT},
    {SocketID::A, DeviceID::SENSOR_LASER},
    {SocketID::A, DeviceID::SENSOR_FP1},
    {SocketID::A, DeviceID::SENSOR_FP2},
    {SocketID::B, DeviceID::SENSOR_FLASH},
};

static Mode::Requirement FlashFocalRequirements[] = {
    {SocketID::A, DeviceID::SENSOR_FP1},
    {SocketID::A, DeviceID::SENSOR_FP2},
    {SocketID::B, DeviceID::SENSOR_FLASH},
};

static Mode::Requirement LaserSensorRequirements[] = {
    {SocketID::A, DeviceID::SENSOR_LASER},
};

static Mode::Requirement LightSourceRequirements[] = {
    {SocketID::LIGHT_UNIT, DeviceID::LIGHT_UNIT_2},
};

static Mode::Requirement ExposureRequirements[] = {
    {SocketID::B, DeviceID::SENSOR_EXP},
    {SocketID::LIGHT_UNIT, DeviceID::LIGHT_UNIT_2},
};

// ============================================================================
// ESP32 Platform
// ============================================================================

#include "input_manager.h"

typedef struct
{
    ModeID mode_id;
    const char *label;
    const char *short_label;
    Mode *(*init_mode)();
} ModeItem;

// Inline functions to instantiate modes
Mode *initSimple() { return new ModeSimple(SimpleRequirements, &LightSource, &SocketA, 1); }
Mode *initFocalV() { return new ModeFocal(FocalRequirements, &LightSource, &SocketA, true); }
Mode *initFocalH() { return new ModeFocal(FocalRequirements, &LightSource, &SocketA, false); }
Mode *initSeries() { return new ModeSimple(SimpleRequirements, &LightSource, &SocketA, Settings::Series.value); }
Mode *initFlashSimple() { return new ModeFlashSimple(FlashSimpleRequirements, &LightSource, &SocketA, &SocketB); }
Mode *initFlashFocal() { return new ModeFlashFocal(FlashFocalRequirements, &LightSource, &SocketA, &SocketB); }
Mode *initLeaf() { return new ModeLeafEfficiency(LaserSensorRequirements, &LightSource, &SocketA); }
Mode *initLight() { return new ModeLightSource(LightSourceRequirements, &LightSource); }
Mode *initExposure() { return new ModeExposure(ExposureRequirements, &LightSource, &SocketB); }

ModeItem ModesList[] = {
    {ModeID::Simple, ModeSimpleName, ShortNameSimple, initSimple},
    {ModeID::FocalVertical, ModeFocalVerticalName, ShortNameFocalVertical, initFocalV},
    {ModeID::FocalHorizontal, ModeFocalHorizontalName, ShortNameFocalHorizontal, initFocalH},
    {ModeID::LightSource, ModeLightSourceName, ShortNameLight, initLight},
    {ModeID::Exposure, ModeExposureName, ShortExposure, initExposure},
    {ModeID::SeriesSimple, ModeSeriesSimpleName, ShortNameSeries, initSeries},
    {ModeID::FlashSimple, ModeFlashSimpleName, ShortNameFlashSimple, initFlashSimple},
    {ModeID::FlashFocal, ModeFlashFocalName, ShortNameFlashFocal, initFlashFocal},
    {ModeID::LeafEfficiency, ModeLeafEfficiencyName, ShortNameLeafEff, initLeaf},
};

class ModeManager
{

public:
    Mode *mode = nullptr;
    ModeID mode_id = ModeID::Simple;
    bool needs_ui_refresh = true;

    ModeManager(ModeItem *modes, uint8_t num_of_items) : modes(modes), num_of_modes(num_of_items){};

    void init()
    {
        set_mode((ModeID)Settings::Mode.value);
    }

    void set_mode(ModeID val)
    {
        if (mode != nullptr)
        {
            delete mode;
            mode = nullptr;
        }

        mode_id = val;

        for (uint8_t i = 0; i < num_of_modes; i++)
        {
            if (modes[i].mode_id == mode_id)
            {
                mode = modes[i].init_mode();
                if (mode->result && mode->selector) {
                    mode->result->selected_item = mode->selector->selected_item();
                }
                selected = i;
                break;
            }
        }
        if (mode == nullptr && num_of_modes > 0)
        {
            mode_id = modes[0].mode_id;
            mode = modes[0].init_mode();
            if (mode->result && mode->selector) {
                mode->result->selected_item = mode->selector->selected_item();
            }
            selected = 0;
            Settings::Mode.update(0);
        }
        needs_ui_refresh = true;
        extern void notify_web_ui(bool);
        notify_web_ui(false);
    }

    void select()
    {
        if (mode->running)
            mode->stop();

        int enc_value = selected;
        int max_value = num_of_modes - 1;
        int window_size = MENU_SIZE - 1;
        int window_pos = min(enc_value, (max_value - window_size));
        if (window_pos < 0) window_pos = 0;

        LCD.clear();

        auto render_menu = [&](int enc_val) {
            if (enc_val > (window_pos + window_size)) {
                window_pos = enc_val - window_size;
            }
            if (enc_val < window_pos) {
                window_pos = enc_val;
            }

            for (int i = 0; i < MENU_SIZE; i++) {
                LCD.setCursor(0, i);
                if (window_pos + i >= num_of_modes) {
                    LCD.print(F("                    "));
                    continue;
                }

                if (enc_val == (window_pos + i)) {
                    LCD.write((uint8_t)Glyph::ARR_RIGHT);
                } else {
                    LCD.write((uint8_t)Glyph::NONE); // Space
                }

                char buf[20];
                snprintf(buf, sizeof(buf), "%-19s", modes[window_pos + i].label);
                LCD.print(buf);
            }
        };

        unsigned long entry_time = millis();
        render_menu(enc_value);
        InputManager::flush();

        InputEvent input_event;
        while (InputManager::waitForEvent(input_event)) {
            if (input_event.type == InputEventType::ENC_CW) {
                if (Settings::ScrollDirection.value == 1) {
                    if (enc_value > 0) enc_value--;
                } else {
                    if (enc_value < max_value) enc_value++;
                }
                render_menu(enc_value);
            } else if (input_event.type == InputEventType::ENC_CCW) {
                if (Settings::ScrollDirection.value == 1) {
                    if (enc_value < max_value) enc_value++;
                } else {
                    if (enc_value > 0) enc_value--;
                }
                render_menu(enc_value);
            } else if (input_event.type == InputEventType::BTN_ENCODER || input_event.type == InputEventType::BTN_START) {
                while (digitalRead(ENCODER_SWITCH_PIN) == LOW || digitalRead(BTN_START_PIN) == LOW) {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }
                if (enc_value != selected) {
                    selected = enc_value;
                    Settings::Mode.update((byte)selected);
                    set_mode(modes[selected].mode_id);
                }
                needs_ui_refresh = true;
                InputManager::flush();
                return;
            } else if (input_event.type == InputEventType::BTN_STOP) {
                while (digitalRead(BTN_STOP_PIN) == LOW) {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }
                needs_ui_refresh = true;
                InputManager::flush();
                return;
            } else if (input_event.type == InputEventType::BTN_MODE) {
                if (millis() - entry_time > 150) {
                    while (digitalRead(BTN_MODE_PIN) == LOW) {
                        vTaskDelay(pdMS_TO_TICKS(10));
                    }
                    needs_ui_refresh = true;
                    InputManager::flush();
                    return;
                }
            } else if (input_event.type == InputEventType::BTN_MENU) {
                while (digitalRead(BTN_MENU_PIN) == LOW) {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }
                needs_ui_refresh = true;
                InputManager::flush();
                g_next_menu = MenuTarget::SETTINGS_MENU;
                return;
            }
        }
    }

    void reload()
    {
        if (mode->running)
            mode->stop();
        set_mode(mode_id);
    }

    char *get_name()
    {
        return (char *)modes[selected].label;
    }

    char *get_short_name()
    {
        return (char *)modes[selected].short_label;
    }

    bool is_runing()
    {
        return mode->running;
    }

    bool is_ready()
    {
        return mode->is_ready();
    }

    void update()
    {
        bool web_sync_needed = false;

        // Detect running->stopped transition from any stop path
        if (was_running && !mode->running)
        {
            needs_ui_refresh = true;
            web_sync_needed = true;
        }
        was_running = mode->running;

        // Detect changing of sockets
        static Glyph last_glyph_a = Glyph::NONE;
        static Glyph last_glyph_b = Glyph::NONE;
        if (SocketA.sensor_glyph() != last_glyph_a || SocketB.sensor_glyph() != last_glyph_b)
        {
            last_glyph_a = SocketA.sensor_glyph();
            last_glyph_b = SocketB.sensor_glyph();
            needs_ui_refresh = true;
            web_sync_needed = true;
        }

        if (web_sync_needed)
        {
            extern void notify_web_ui(bool);
            notify_web_ui(false);
        }

        if (needs_ui_refresh)
        {
            LCD.clear();
            // Match Nano format layout: adding extra space padding to prevent overlap with mode selector
            char buff[21];
            snprintf(buff, sizeof(buff), "[%c|%c] %-9s", (uint8_t)SocketA.sensor_glyph(), (uint8_t)SocketB.sensor_glyph(), get_short_name());
            LCD.setCursor(0, 0);
            LCD.print(buff);
            mode->print_label();

            if (!mode->running)
            {
                if (mode->is_ready())
                {
                    LCD.setCursor(4, 2);
                    LCD.print(F("Press  Start"));
                }
                else
                {
                    LCD.setCursor(4, 2);
                    LCD.print(F(" Not  Ready "));
                }
            }

            // LCD was just cleared above; mark Result stale so the running block below redraws it
            if (mode->result != nullptr)
            {
                mode->result->invalidate_lcd();
            }

            needs_ui_refresh = false;
        }

        if (mode->running)
        {
            if (mode->result != nullptr)
            {
                mode->result->print();
            }
        }
    }

    void start()
    {
        InputManager::flush();
        if (mode->is_ready())
        {
            Buzzer.beep();
            mode->start();
            needs_ui_refresh = true;
            extern void notify_web_ui(bool);
            notify_web_ui(false);
        }
        else
        {
            Buzzer.error();
        }
    }

    void run()
    {
        mode->run();
    }

    // Normal user stop (clean, instant, silent)
    void stop()
    {
        if (mode->running)
        {
            mode->stop();
            was_running = false;
            needs_ui_refresh = true;
            update(); // Draw "Press Start" immediately (0ms)
            InputManager::flush();
            extern void notify_web_ui(bool);
            notify_web_ui(false);
        }
    }

    // Emergency stop in case Sensor was disconnected
    void emergency_stop()
    {
        if (mode->running)
        {
            mode->stop();
            was_running = false;
            Buzzer.error();
            needs_ui_refresh = true;
            InputManager::flush();
            extern void notify_web_ui(bool);
            notify_web_ui(false);
        }
    }

    void calibrate()
    {
        if (mode->is_ready())
        {
            mode->calibrate();
            needs_ui_refresh = true;
            extern void notify_web_ui(bool);
            notify_web_ui(false);
        }
        else
        {
            Buzzer.error();
        }
    }

    void selector_next()
    {
        mode->selector_next();
        if (mode && mode->selector && mode->result) {
            mode->result->selected_item = mode->selector->selected_item();
            // Mark stale instead of drawing immediately so idle "Press Start" screen is not overwritten
            mode->result->invalidate_lcd();
        }
        extern void notify_web_ui(bool);
        notify_web_ui(false);
    }

    void selector_prev()
    {
        mode->selector_prev();
        if (mode && mode->selector && mode->result) {
            mode->result->selected_item = mode->selector->selected_item();
            // Mark stale instead of drawing immediately so idle "Press Start" screen is not overwritten
            mode->result->invalidate_lcd();
        }
        extern void notify_web_ui(bool);
        notify_web_ui(false);
    }

private:
    ModeItem *modes;
    const uint8_t num_of_modes;
    int selected = 0;
    bool was_running = false;
};

extern ModeManager ModeMgr;
ModeManager ModeMgr(ModesList, SIZEOF(ModesList));



#endif
