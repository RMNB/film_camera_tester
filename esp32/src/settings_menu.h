/*

    Settings Menu

    Copyright (C) 2021  Serhiy Rozum

*/
#pragma once

#ifndef _SETTINGS_MENU_H
#define _SETTINGS_MENU_H

#include <Arduino.h>
#include "config.h"
#include "settings.h"
#include "selection_items.h"

#include "input_manager.h"
#include "wifi_handler.h"
#include "web_server_handler.h"

typedef struct {
  const char *label;
  Setting<byte> *setting;
  const ByteSelectionItem *selections;
  uint8_t num_of_selections;
  uint8_t menu_id; // For handling submenus or actions
} SettingsMenuItem;

// Define a separate menu for WiFi options
const SettingsMenuItem wifi_menu_items[] = {
    {"WiFi Setup", nullptr, (SelectionItem<byte> *)nullptr, 0, 1},  // ID 1
    {"WiFi Status", nullptr, (SelectionItem<byte> *)nullptr, 0, 2}, // ID 2
    {"Start AP Mode", nullptr, (SelectionItem<byte> *)nullptr, 0, 5}, // ID 5
    {"WiFi Power", &Settings::WiFiEnabled, SelectionItems::OnOff, SIZEOF(SelectionItems::OnOff), 0},
};

const SettingsMenuItem settings[] = {
    {"K Value", &Settings::KValue, SelectionItems::KValue, SIZEOF(SelectionItems::KValue), 0},
    {"EV Shift", &Settings::EVShift, SelectionItems::EVShift, SIZEOF(SelectionItems::EVShift), 0},
    {"Frame Width", &Settings::FrameWidth, SelectionItems::FrameWidth, SIZEOF(SelectionItems::FrameWidth), 0},
    {"Frame Height", &Settings::FrameHeight, SelectionItems::FrameHeight, SIZEOF(SelectionItems::FrameHeight), 0},
    {"Speeds Range", &Settings::Speeds, SelectionItems::SpeedsRange, SIZEOF(SelectionItems::SpeedsRange), 0},
    {"Test Series", &Settings::Series, SelectionItems::SeriesSize, SIZEOF(SelectionItems::SeriesSize), 0},
    {"Op. Balance", &Settings::OpeningBalance, nullptr, 201, 0},
    {"Cl. Balance", &Settings::ClosingBalance, nullptr, 201, 0},
    {"Sound", &Settings::Sound, SelectionItems::OnOff, SIZEOF(SelectionItems::OnOff), 0},
    {"Scroll", &Settings::ScrollDirection, SelectionItems::ScrollModes, SIZEOF(SelectionItems::ScrollModes), 0},
    {"Sensor", &Settings::SensorType, SelectionItems::SensorType, SIZEOF(SelectionItems::SensorType), 0},
    {"Simple Mode", &Settings::SimpleType, SelectionItems::SimpleType, SIZEOF(SelectionItems::SimpleType), 0},
    {"Focal Math", &Settings::FocalMath, SelectionItems::FocalMath, SIZEOF(SelectionItems::FocalMath), 0},
    {"Reset Light Tables", nullptr, nullptr, 0, 4}, // ID 4 for Reset Action
    {"WiFi", nullptr, nullptr, 0, 3}, // ID 3 for WiFi Submenu
    {"Exit Menu", nullptr, nullptr, 0, 0},
};

class SettingsMenu
{

public:
    SettingsMenu(SettingsMenuItem *items, uint8_t num_of_items) : items(items), num_of_items(num_of_items){};

    void select()
    {
        LCD.clear();
        int enc_value = 0;
        int window_pos = 0;
        unsigned long entry_time = millis();

        auto render_menu = [&](int enc_val) {
            if (enc_val < window_pos)
                window_pos = enc_val;
            if (enc_val >= (window_pos + 4))
                window_pos = enc_val - 3;

            for (uint8_t i = 0; i < MENU_SIZE; i++)
            {
                LCD.setCursor(0, i);
                if ((window_pos + i) >= num_of_items) {
                    LCD.print(F("                    ")); // Clear line
                    continue;
                }
                if ((window_pos + i) == enc_val)
                {
                    selected_pos = i;
                    LCD.print(F(">"));
                }
                else
                {
                    LCD.print(F(" "));
                }

                char tmp_label[10] = "";
                const char *selected_item_label = "";

                if (items[window_pos + i].setting != nullptr)
                {
                    if (items[window_pos + i].selections == nullptr) {
                        float ms = (items[window_pos + i].setting->value - 100) * 0.01f;
                        dtostrf(ms, 5, 2, tmp_label);
                        if (ms > 0 && tmp_label[0] == ' ') tmp_label[0] = '+';
                    } else {
                        Format::selector_label(items[window_pos + i].selections, items[window_pos + i].num_of_selections, items[window_pos + i].setting->value, tmp_label);
                    }
                    selected_item_label = tmp_label;

                    char lineBuf[21]; 
                    memset(lineBuf, ' ', 19);
                    lineBuf[19] = '\0';
                    
                    int valLen = strlen(selected_item_label);
                    if (valLen > 19) valLen = 19;
                    
                    int labelLimit = 18 - valLen;
                    int labelLen = strlen(items[window_pos + i].label);
                    if (labelLen > labelLimit) labelLen = labelLimit;
                    
                    memcpy(lineBuf, items[window_pos + i].label, labelLen);
                    memcpy(lineBuf + (19 - valLen), selected_item_label, valLen);
                    LCD.print(lineBuf);
                }
                else
                {
                    char lineBuf[21];
                    memset(lineBuf, ' ', 19);
                    lineBuf[19] = '\0';
                    int labelLen = strlen(items[window_pos + i].label);
                    if (labelLen > 19) labelLen = 19;
                    memcpy(lineBuf, items[window_pos + i].label, labelLen);
                    LCD.print(lineBuf);
                }
            }
        };

        render_menu(enc_value);
        InputManager::flush();

        InputEvent input_event;
        while (InputManager::waitForEvent(input_event))
        {
            if (input_event.type == InputEventType::ENC_CW)
            {
                if (Settings::ScrollDirection.value == 1) {
                    enc_value = (enc_value <= 0) ? (num_of_items - 1) : (enc_value - 1);
                } else {
                    enc_value = (enc_value >= num_of_items - 1) ? 0 : (enc_value + 1);
                }
                render_menu(enc_value);
            }
            else if (input_event.type == InputEventType::ENC_CCW)
            {
                if (Settings::ScrollDirection.value == 1) {
                    enc_value = (enc_value >= num_of_items - 1) ? 0 : (enc_value + 1);
                } else {
                    enc_value = (enc_value <= 0) ? (num_of_items - 1) : (enc_value - 1);
                }
                render_menu(enc_value);
            }
            else if (input_event.type == InputEventType::BTN_ENCODER || input_event.type == InputEventType::BTN_START)
            {
                if (items[enc_value].menu_id == 3)
                { // WiFi Submenu
                    SettingsMenu wifi_submenu((SettingsMenuItem *)wifi_menu_items, SIZEOF(wifi_menu_items));
                    wifi_submenu.select();
                    LCD.clear();
                    render_menu(enc_value);
                    InputManager::flush();
                    continue;
                }

                if (items[enc_value].menu_id == 1)
                { // WiFi Setup
                    WiFiHandler::setup();
                    LCD.clear();
                    render_menu(enc_value);
                    InputManager::flush();
                    continue;
                }

                if (items[enc_value].menu_id == 2)
                { // WiFi Status
                    WiFiHandler::showStatus();
                    LCD.clear();
                    render_menu(enc_value);
                    InputManager::flush();
                    continue;
                }

                if (items[enc_value].menu_id == 5)
                { // Start AP Mode
                    WiFiHandler::startApMode();
                    WiFiHandler::showStatus();
                    LCD.clear();
                    render_menu(enc_value);
                    InputManager::flush();
                    continue;
                }

                if (items[enc_value].menu_id == 4)
                { // Reset Light Tables
                    LCD.clear();
                    LCD.setCursor(0, 0);
                    LCD.print(F("Reset EV Tables?"));
                    LCD.setCursor(0, 1);
                    LCD.print(F("Press Start: OK"));
                    LCD.setCursor(0, 2);
                    LCD.print(F("Press Stop: Cancel"));
                    
                    InputManager::flush();
                    bool confirmed = false;
                    InputEvent reset_event;
                    while (InputManager::waitForEvent(reset_event, pdMS_TO_TICKS(3000))) {
                        if (reset_event.type == InputEventType::BTN_START) {
                            confirmed = true;
                            break;
                        }
                        if (reset_event.type == InputEventType::BTN_STOP || reset_event.type == InputEventType::BTN_MENU) {
                            break;
                        }
                    }

                    if (confirmed) {
                        LCD.clear();
                        LCD.setCursor(0, 1);
                        LCD.print(F("Resetting..."));
                        Settings::resetLightTables();
                        vTaskDelay(pdMS_TO_TICKS(1000));
                    }
                    
                    LCD.clear();
                    render_menu(enc_value);
                    InputManager::flush();
                    continue;
                }

                if (items[enc_value].setting == nullptr)
                {
                    while (digitalRead(ENCODER_SWITCH_PIN) == LOW || digitalRead(BTN_START_PIN) == LOW) {
                        vTaskDelay(pdMS_TO_TICKS(10));
                    }
                    InputManager::flush();
                    return;
                }
                else
                {
                    selected = enc_value;
                    select_setting_value();
                    render_menu(enc_value);
                    InputManager::flush();
                }
            }
            else if (input_event.type == InputEventType::BTN_STOP)
            {
                while (digitalRead(BTN_STOP_PIN) == LOW) {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }
                InputManager::flush();
                return;
            }
            else if (input_event.type == InputEventType::BTN_MENU)
            {
                if (millis() - entry_time > 150) {
                    while (digitalRead(BTN_MENU_PIN) == LOW) {
                        vTaskDelay(pdMS_TO_TICKS(10));
                    }
                    InputManager::flush();
                    return;
                }
            }
            else if (input_event.type == InputEventType::BTN_MODE)
            {
                while (digitalRead(BTN_MODE_PIN) == LOW) {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }
                InputManager::flush();
                g_next_menu = MenuTarget::MODE_MENU;
                return;
            }
        }
    }

private:
    int selected = 0;
    byte selected_pos;

    SettingsMenuItem *items;
    uint8_t num_of_items;

    ItemsSelector<byte> *selector;

    void select_setting_value()
    {
        if (items[selected].selections == nullptr) {
            // High-Res Numeric Editor
            LCD.setCursor(15, selected_pos);
            LCD.blink();
            byte val = items[selected].setting->value;

            InputManager::flush();
            InputEvent input_event;
            while (InputManager::waitForEvent(input_event)) {
                if (input_event.type == InputEventType::ENC_CW) {
                    int delta = (Settings::ScrollDirection.value == 1) ? -1 : 1;
                    int newVal = (int)val + delta;
                    if (newVal >= 0 && newVal < items[selected].num_of_selections) {
                        val = (byte)newVal;
                        LCD.setCursor(15, selected_pos);
                        char tmp[10];
                        float ms = (val - 100) * 0.01f;
                        dtostrf(ms, 5, 2, tmp);
                        if (ms > 0 && tmp[0] == ' ') tmp[0] = '+';
                        char buf[7];
                        sprintf(buf, "%5s", tmp);
                        LCD.print(buf);
                        LCD.setCursor(15, selected_pos);
                    }
                } else if (input_event.type == InputEventType::ENC_CCW) {
                    int delta = (Settings::ScrollDirection.value == 1) ? 1 : -1;
                    int newVal = (int)val + delta;
                    if (newVal >= 0 && newVal < items[selected].num_of_selections) {
                        val = (byte)newVal;
                        LCD.setCursor(15, selected_pos);
                        char tmp[10];
                        float ms = (val - 100) * 0.01f;
                        dtostrf(ms, 5, 2, tmp);
                        if (ms > 0 && tmp[0] == ' ') tmp[0] = '+';
                        char buf[7];
                        sprintf(buf, "%5s", tmp);
                        LCD.print(buf);
                        LCD.setCursor(15, selected_pos);
                    }
                } else if (input_event.type == InputEventType::BTN_ENCODER || input_event.type == InputEventType::BTN_START) {
                    items[selected].setting->update(val);
                    WebServerHandler::broadcastSettings();
                    Buzzer.beep();
                    break;
                } else if (input_event.type == InputEventType::BTN_STOP || input_event.type == InputEventType::BTN_MENU) {
                    break;
                }
            }
            LCD.noBlink();
            InputManager::flush();
            return;
        }

        int maxOptionLen = 0;
        for (int j = 0; j < items[selected].num_of_selections; j++) {
            ByteSelectionItem si;
            memcpy_P(&si, &items[selected].selections[j], sizeof(ByteSelectionItem));
            int sl = strlen(si.label);
            if (sl > maxOptionLen) maxOptionLen = sl;
        }
        int startCol = 20 - maxOptionLen;
        selector = new ItemsSelector<byte>(items[selected].selections, items[selected].num_of_selections, items[selected].setting->value, startCol, selected_pos, true);
        
        if (selector->select()) {
            items[selected].setting->update(selector->selected_item().value);
            WebServerHandler::broadcastSettings();
        } else {
            // Restore visual state if cancelled
            selector->selected = Utills::find_index_of(items[selected].setting->value, items[selected].selections, items[selected].num_of_selections);
            selector->show();
        }
        LCD.noBlink();

        delete selector;
        selector = NULL;
    }
};

SettingsMenu Menu((SettingsMenuItem *)settings, SIZEOF(settings));

#endif
