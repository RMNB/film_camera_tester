/*

    Items Selector

    Displays SettingItems and allows to cycle through them either using Encoder directly or by
    driving selection from outside using methods 'next' / 'prev'

    Copyright (C) 2021  Serhiy Rozum

*/

#pragma once

#ifndef _SETTINGS_SELECTOR_H
#define _SETTINGS_SELECTOR_H

#include <Arduino.h>
#include "config.h"
#include "utills.h"
#include "selection_items.h"
#include "input_manager.h"
#include "settings.h"

template <typename T> 
class ItemsSelector
{

public:
    byte selected;

    ItemsSelector(const SelectionItem<T> *items, uint8_t num_of_items, T selected_value, uint8_t col, uint8_t row, bool blink = false)
        : items(items), num_of_items(num_of_items), _col(col), _row(row), _blink(blink)
    {
        selected = Utills::find_index_of(selected_value, items, num_of_items);
        // Calculate max item label length to pad formatted option text when scrolling,
        // preventing leftover trailing characters (e.g., "Focal" -> "Leaf") on LCD.
        _width = 0;
        for (uint8_t i = 0; i < num_of_items; i++) {
            SelectionItem<T> item;
            memcpy_P(&item, &items[i], sizeof(SelectionItem<T>));
            uint8_t len = strlen(item.label);
            if (len > _width) _width = len;
        }
    };

    // Returns true if confirmed by encoder, false if cancelled by stop button
    bool select()
    {
        show();
        while (digitalRead(ENCODER_SWITCH_PIN) == LOW) {
            vTaskDelay(pdMS_TO_TICKS(5));
        }
        InputManager::flush();

        InputEvent input_event;
        while (InputManager::waitForEvent(input_event))
        {
            if (input_event.type == InputEventType::ENC_CW)
            {
                if (Settings::ScrollDirection.value == 1) prev(); else next();
            }
            else if (input_event.type == InputEventType::ENC_CCW)
            {
                if (Settings::ScrollDirection.value == 1) next(); else prev();
            }
            else if (input_event.type == InputEventType::BTN_ENCODER || input_event.type == InputEventType::BTN_START)
            {
                if (_blink) LCD.noBlink();
                Buzzer.beep();
                while (digitalRead(ENCODER_SWITCH_PIN) == LOW) {
                    vTaskDelay(pdMS_TO_TICKS(5));
                }
                InputManager::flush();
                return true;
            }
            else if (input_event.type == InputEventType::BTN_STOP)
            {
                if (_blink) LCD.noBlink();
                while (digitalRead(BTN_STOP_PIN) == LOW) {
                    vTaskDelay(pdMS_TO_TICKS(5));
                }
                InputManager::flush();
                return false;
            }
        }
        return false;
    }

    void next()
    {
        if (selected < (num_of_items - 1))
        {
            selected++;
            show();
        }
    }

    void prev()
    {
        if (selected > 0)
        {
            selected--;
            show();
        }
    }

    void show()
    {
        LCD.setCursor(_col, _row);

        char buf[21];
        if (_custom_format) {
            sprintf(buf, _format_string, selected_item().label);
        } else {
            sprintf(buf, "%*s", _width, selected_item().label);
        }
        LCD.print(buf);

        if (_blink)
        {
            LCD.setCursor(_col, _row);
            LCD.blink();
        }

    }

    void set_format(const char *format) {
        strcpy(_format_string, format);
        _custom_format = true;
    }

    SelectionItem<T> selected_item(){
        SelectionItem<T> item;
        memcpy_P(&item, &items[selected], sizeof(SelectionItem<T>));
        return item;
    }

private:
    const SelectionItem<T> *items;
    uint8_t num_of_items;

    uint8_t _col;
    uint8_t _row;
    uint8_t _width = 0;
    char _format_string[10] = "%s";
    bool _custom_format = false;
    boolean _blink;
};

#endif
