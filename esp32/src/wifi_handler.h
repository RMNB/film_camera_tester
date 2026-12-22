#pragma once

#ifndef _WIFI_HANDLER_H
#define _WIFI_HANDLER_H

#include "active_buzzer.h"
#include "settings.h"
#include "input_manager.h"
#include <Arduino.h>
#include "async_lcd.h"
#include <Network.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <WiFi.h>
#include "esp_wifi.h"
#include "esp_bt.h"
#include <string.h>

extern AsyncLCD LCD;
extern ActiveBuzzer Buzzer;

enum WiFiState {
  WIFI_STATE_OFF,
  WIFI_STATE_CONNECTING_STA,
  WIFI_STATE_CONNECTED_STA,
  WIFI_STATE_AP_MODE
};

class WiFiHandler {
private:
  inline static DNSServer _dnsServer;
  inline static bool _mdns_started = false;
  inline static WiFiState _state = WIFI_STATE_OFF;
  inline static unsigned long _sta_connect_start = 0;
  inline static bool _pending_connect = false;
  inline static char _pending_ssid[33] = {0};
  inline static char _pending_pass[65] = {0};

public:
  static bool isApMode() { return _state == WIFI_STATE_AP_MODE; }
  static bool isConnecting() { return _state == WIFI_STATE_CONNECTING_STA; }
  
  static String currentSsid() {
    if (_state == WIFI_STATE_AP_MODE) return "FilmCameraTester-AP";
    return String(Settings::WiFi.value.ssid);
  }

  static void queueConnect(const char *ssid, const char *pass) {
    strncpy(_pending_ssid, ssid, sizeof(_pending_ssid) - 1);
    _pending_ssid[sizeof(_pending_ssid) - 1] = '\0';
    if (pass) {
      strncpy(_pending_pass, pass, sizeof(_pending_pass) - 1);
      _pending_pass[sizeof(_pending_pass) - 1] = '\0';
    } else {
      _pending_pass[0] = '\0';
    }
    _pending_connect = true;
  }

  static void startApMode() {
    Serial.println("\n--- Starting SoftAP Mode (Workshop Mode) ---");
    _state = WIFI_STATE_AP_MODE;
    if (_mdns_started) {
      MDNS.end();
      _mdns_started = false;
    }
    WiFi.disconnect();
    WiFi.mode(WIFI_AP_STA);
    IPAddress apIP(192, 168, 4, 1);
    IPAddress netMask(255, 255, 255, 0);
    WiFi.softAPConfig(apIP, apIP, netMask);
    WiFi.softAP("FilmCameraTester-AP");

    _dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    _dnsServer.start(53, "*", apIP);

    if (MDNS.begin("cameratester")) {
      MDNS.addService("http", "tcp", 80);
      _mdns_started = true;
    }
    ArduinoOTA.setHostname("cameratester");
    ArduinoOTA.begin();
    Serial.println("SoftAP active on http://192.168.4.1 (FilmCameraTester-AP)");
  }

  static void setPower(bool enable) {
    if (enable) {
      Serial.println("WiFi Power ON");
      begin();
    } else {
      Serial.println("WiFi Power OFF");
      _dnsServer.stop();
      if (_mdns_started) {
        MDNS.end();
        _mdns_started = false;
      }
      WiFi.softAPdisconnect(true);
      WiFi.disconnect(true);
      WiFi.mode(WIFI_OFF);
      esp_wifi_stop();
      btStop();
      esp_bt_controller_disable();
      _state = WIFI_STATE_OFF;
    }
  }

  static void begin() {
    WiFiSettings ws = Settings::WiFi.value;
    if (ws.auto_connect && strlen(ws.ssid) > 0) {
      Serial.println("\n--- WiFi Auto-Connect Debug ---");
      Serial.printf("SSID: [%s]\n", ws.ssid);
      Serial.println("-------------------------------\n");

      _state = WIFI_STATE_CONNECTING_STA;
      _sta_connect_start = millis();
      WiFi.mode(WIFI_STA);
      WiFi.begin(ws.ssid, ws.password);
      
      ArduinoOTA.setHostname("cameratester");
      ArduinoOTA.begin();
    } else {
      startApMode();
    }
  }

  static void handle() {
    if (_pending_connect) {
      _pending_connect = false;
      WiFiSettings ws;
      strncpy(ws.ssid, _pending_ssid, sizeof(ws.ssid) - 1);
      ws.ssid[sizeof(ws.ssid) - 1] = '\0';
      strncpy(ws.password, _pending_pass, sizeof(ws.password) - 1);
      ws.password[sizeof(ws.password) - 1] = '\0';
      ws.auto_connect = true;
      Settings::WiFi.update(ws);

      _dnsServer.stop();
      WiFi.softAPdisconnect(true);
      WiFi.disconnect(true);
      WiFi.mode(WIFI_STA);
      WiFi.begin(ws.ssid, ws.password);
      _state = WIFI_STATE_CONNECTING_STA;
      _sta_connect_start = millis();
      Serial.printf("Connecting to configured Wi-Fi: %s\n", ws.ssid);
      return;
    }

    if (_state == WIFI_STATE_CONNECTING_STA) {
      if (WiFi.status() == WL_CONNECTED) {
        _state = WIFI_STATE_CONNECTED_STA;
        if (!_mdns_started) {
          if (MDNS.begin("cameratester")) {
            MDNS.addService("http", "tcp", 80);
            Serial.println("mDNS responder started: http://cameratester.local");
            _mdns_started = true;
          }
        }
        ArduinoOTA.handle();
        Buzzer.bebeep();
        Serial.printf("Connected to %s! IP: %s\n", Settings::WiFi.value.ssid, WiFi.localIP().toString().c_str());
      } else if (millis() - _sta_connect_start > 15000) {
        Serial.println("Station connection timed out (15s). Falling back to SoftAP...");
        startApMode();
      }
    } else if (_state == WIFI_STATE_CONNECTED_STA) {
      if (WiFi.status() == WL_CONNECTED) {
        ArduinoOTA.handle();
      } else {
        if (_mdns_started) {
          MDNS.end();
          _mdns_started = false;
        }
        _state = WIFI_STATE_CONNECTING_STA;
        _sta_connect_start = millis();
      }
    } else if (_state == WIFI_STATE_AP_MODE) {
      _dnsServer.processNextRequest();
      ArduinoOTA.handle();
    }
  }

  static void showStatus() {
    LCD.clear();
    delay(10);
    
    LCD.setCursor(0, 0);
    LCD.print("WiFi Status         ");
    
    LCD.setCursor(0, 1);
    if (_state == WIFI_STATE_AP_MODE) {
      LCD.print("Mode: Standalone AP ");
      LCD.setCursor(0, 2);
      LCD.print("SSID: CameraTesterAP");
      LCD.setCursor(0, 3);
      LCD.print("IP:   192.168.4.1   ");
    } else if (WiFi.status() == WL_CONNECTED) {
      LCD.print("Connected           ");
      
      LCD.setCursor(0, 2);
      String ip = "IP: " + WiFi.localIP().toString();
      while(ip.length() < 20) ip += " ";
      LCD.print(ip.substring(0, 20));
      
      LCD.setCursor(0, 3);
      String ssid_str = "SSID: " + String(Settings::WiFi.value.ssid);
      while(ssid_str.length() < 20) ssid_str += " ";
      LCD.print(ssid_str.substring(0, 20));
    } else {
      LCD.print("Connecting...       ");
      LCD.setCursor(0, 2);
      LCD.print("                    ");
      LCD.setCursor(0, 3);
      LCD.print("                    ");
    }

    bool viewing = true;
    InputManager::flush();
    while (viewing) {
      InputEvent input_event;
      if (InputManager::waitForEvent(input_event, pdMS_TO_TICKS(50))) {
        if (input_event.type == InputEventType::BTN_STOP ||
            input_event.type == InputEventType::BTN_MENU ||
            input_event.type == InputEventType::BTN_ENCODER ||
            input_event.type == InputEventType::BTN_START) {
          viewing = false;
          Buzzer.beep();
        }
      }
      delay(10);
    }
  }

  static void setup() {
    bool wasConnected = (WiFi.status() == WL_CONNECTED);

    LCD.clear();
    LCD.setCursor(0, 0);
    LCD.print("WiFi Scanning...");
    LCD.setCursor(0, 3);
    LCD.print("[STOP] Cancel");

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);

    // Async scan so BTN_STOP can abort cleanly instead of blocking 2-5 s
    WiFi.scanDelete();
    WiFi.scanNetworks(true);

    InputManager::flush();
    int n = WIFI_SCAN_RUNNING;
    while ((n = WiFi.scanComplete()) == WIFI_SCAN_RUNNING) {
      InputEvent ev;
      while (InputManager::popEvent(ev)) {
        if (ev.type == InputEventType::BTN_STOP) {
          WiFi.scanDelete();
          Buzzer.beep();
          if (wasConnected) begin();
          return;
        }
      }
      delay(20);
    }

    if (n <= 0) {
      WiFi.scanDelete();
      LCD.setCursor(0, 1);
      LCD.print("No networks found");
      delay(2000);
      if (wasConnected) begin(); // Restore previous
      return;
    }

    int selected = 0;
    int last_selected = -1;
    bool picking = true;
    InputManager::flush();
    while (picking) {
      InputEvent input_event;
      while (InputManager::popEvent(input_event)) {
        if (input_event.type == InputEventType::ENC_CW) {
          if (Settings::ScrollDirection.value == 1) {
            selected = (selected <= 0) ? (n - 1) : (selected - 1);
          } else {
            selected = (selected >= n - 1) ? 0 : (selected + 1);
          }
        } else if (input_event.type == InputEventType::ENC_CCW) {
          if (Settings::ScrollDirection.value == 1) {
            selected = (selected >= n - 1) ? 0 : (selected + 1);
          } else {
            selected = (selected <= 0) ? (n - 1) : (selected - 1);
          }
        } else if (input_event.type == InputEventType::BTN_ENCODER || input_event.type == InputEventType::BTN_START) {
          enterPassword(WiFi.SSID(selected).c_str(), wasConnected);
          picking = false;
        } else if (input_event.type == InputEventType::BTN_STOP) {
          picking = false;
          if (wasConnected) begin(); // Reconnect if canceled
        }
      }

      if (selected != last_selected) {
        last_selected = selected;

        char headerBuf[21];
        snprintf(headerBuf, sizeof(headerBuf), "WiFi Net [%d/%d]     ", selected + 1, n);
        LCD.setCursor(0, 0);
        LCD.print(headerBuf);

        LCD.setCursor(0, 1);
        LCD.print("                    ");
        LCD.setCursor(0, 2);
        LCD.print("                    ");
        LCD.setCursor(0, 3);
        LCD.print("                    ");

        String ssid = WiFi.SSID(selected);
        if (ssid.length() <= 20) {
          LCD.setCursor(0, 1);
          LCD.print(ssid);
        } else {
          LCD.setCursor(0, 1);
          LCD.print(ssid.substring(0, 20));
          LCD.setCursor(0, 2);
          LCD.print(ssid.substring(20));
        }

        LCD.setCursor(0, 3);
        char rssiBuf[21];
        snprintf(rssiBuf, sizeof(rssiBuf), "RSSI: %d dBm", WiFi.RSSI(selected));
        LCD.print(rssiBuf);
      }

      delay(10);
    }
    WiFi.scanDelete();
  }

private:
  static void enterPassword(const char *ssid, bool wasConnected) {
    char password[65] = {0};
    int charIdx = 0;
    char lastChar = 'a';
    char currentChar = 'a';
    bool charActive = false; // Blank blinking cursor until rotated or pressed
    bool entering = true;
    bool redraw = true; // Only redraw when something changes to protect hardware blink

    LCD.clear();
    delay(10);
    LCD.setCursor(0, 0);
    LCD.print("SSID: ");
    LCD.print(ssid);

    LCD.blink(); // Enable blinking block cursor for "inverted cell" effect

    while (entering) {
      if (redraw) {
        // Clear rows 1 and 2 for password display
        LCD.setCursor(0, 1);
        LCD.print("                    ");
        LCD.setCursor(0, 2);
        LCD.print("                    ");

        LCD.setCursor(0, 1);
        LCD.print("Pass: ");
        
        int passLen = strlen(password);
        for (int i = 0; i < passLen; i++) {
          if (i < 14) {
            LCD.setCursor(6 + i, 1);
          } else {
            LCD.setCursor(i - 14, 2);
          }
          LCD.write(password[i]);
        }

        int cursorCol = (passLen < 14) ? (6 + passLen) : (passLen - 14);
        int cursorRow = (passLen < 14) ? 1 : 2;

        LCD.setCursor(cursorCol, cursorRow);
        LCD.write(charActive ? currentChar : ' ');
        
        // Move cursor back to the character so it blinks ON it
        LCD.setCursor(cursorCol, cursorRow);
        redraw = false;
      }
      
      InputEvent input_event;
      while (InputManager::popEvent(input_event)) {
        if (input_event.type == InputEventType::ENC_CW || input_event.type == InputEventType::ENC_CCW) {
          int enc_dir = (input_event.type == InputEventType::ENC_CW) ?
                        ((Settings::ScrollDirection.value == 1) ? -1 : 1) :
                        ((Settings::ScrollDirection.value == 1) ? 1 : -1);
          if (!charActive) {
            charActive = true;
            currentChar = lastChar;
          }
          if (enc_dir > 0) {
            currentChar++;
            if (currentChar > 126) currentChar = 32;
          } else {
            currentChar--;
            if (currentChar < 32) currentChar = 126;
          }
          redraw = true;
        } else if (input_event.type == InputEventType::BTN_MENU) {
          charActive = true;
          if (currentChar >= 'a' && currentChar <= 'z') currentChar -= 32;
          else if (currentChar >= 'A' && currentChar <= 'Z') currentChar += 32;
          else currentChar = 'A';
          Buzzer.beep();
          redraw = true;
        } else if (input_event.type == InputEventType::BTN_MODE) {
          charActive = true;
          if (currentChar >= 'A' && currentChar <= 'z') currentChar = '0';
          else if (currentChar >= '0' && currentChar <= '9') currentChar = '!';
          else currentChar = 'a';
          Buzzer.beep();
          redraw = true;
        } else if (input_event.type == InputEventType::BTN_ENCODER) {
          if (charActive && charIdx < 64) {
            password[charIdx++] = currentChar;
            password[charIdx] = '\0';
            lastChar = currentChar;
            charActive = false; // Next slot is blank until user interacts
            Buzzer.beep();
            redraw = true;
          }
        } else if (input_event.type == InputEventType::BTN_START) {
          LCD.noBlink();
          WiFiSettings ws;
          strncpy(ws.ssid, ssid, 32);
          ws.ssid[32] = '\0';
          strncpy(ws.password, password, 64);
          ws.password[64] = '\0';
          ws.auto_connect = true;
          Settings::WiFi.update(ws);

          Serial.println("\n--- WiFi Connection Debug ---");
          Serial.printf("Connecting to SSID: [%s]\n", ws.ssid);
          Serial.printf("Password length:    %u chars\n", (unsigned)strlen(ws.password));
          Serial.println("----------------------------\n");

          LCD.clear();
          LCD.setCursor(0, 0);
          LCD.print("Connecting...");
          LCD.setCursor(0, 3);
          LCD.print("[STOP] Cancel");

          WiFi.disconnect(true);
          delay(100);

          // Capture disconnect reasons (removed after attempt to prevent handler leak)
          static int last_disconnect_reason = 0;
          last_disconnect_reason = 0; // reset
          wifi_event_id_t evtId = WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
            if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
              last_disconnect_reason = info.wifi_sta_disconnected.reason;
              Serial.printf("WiFi Disconnected. Reason Code: %d\n", last_disconnect_reason);
            }
          });

          WiFi.begin(ws.ssid, ws.password);

          InputManager::flush();
          unsigned long connect_start = millis();
          unsigned long last_dot_ms = connect_start;
          uint8_t dot_count = 0;
          bool cancelled = false;

          while (WiFi.status() != WL_CONNECTED && (millis() - connect_start) < 30000UL) { // 30 sec timeout
            InputEvent ev;
            while (InputManager::popEvent(ev)) {
              if (ev.type == InputEventType::BTN_STOP) {
                cancelled = true;
                break;
              }
            }
            if (cancelled) break;

            if (millis() - last_dot_ms >= 1000UL) {
              last_dot_ms = millis();
              dot_count = (dot_count + 1) % 4;
              LCD.setCursor(10, 0);
              LCD.print(dot_count == 0 ? "   " : (dot_count == 1 ? ".  " : (dot_count == 2 ? ".. " : "...")));
            }
            delay(20);
          }

          WiFi.removeEvent(evtId);

          if (cancelled) {
            WiFi.disconnect(true);
            Buzzer.beep();
            // Return immediately to password entry so user can fix a typo
            LCD.clear();
            LCD.setCursor(0, 0);
            LCD.print("SSID: ");
            LCD.print(ssid);
            LCD.blink();
            redraw = true;
            InputManager::flush();
          } else if (WiFi.status() == WL_CONNECTED) {
            _state = WIFI_STATE_CONNECTED_STA;
            LCD.clear();
            LCD.setCursor(0, 0);
            LCD.print("WiFi Connected!");
            LCD.setCursor(0, 1);
            LCD.print(WiFi.localIP().toString());
            Buzzer.bebeep();
            delay(2500);
            entering = false;
            break;
          } else {
            LCD.clear();
            LCD.setCursor(0, 0);
            LCD.print("Failed Code:");
            LCD.print(last_disconnect_reason);
            LCD.setCursor(0, 1);
            LCD.print("Pass/SSID Wrong?");
            Buzzer.error();
            delay(3000);
            
            // Re-render UI after error screen
            LCD.clear();
            LCD.setCursor(0, 0);
            LCD.print("SSID: ");
            LCD.print(ssid);
            LCD.blink();
            redraw = true;
            InputManager::flush();
          }
        } else if (input_event.type == InputEventType::BTN_STOP) {
          if (charIdx > 0) {
            password[--charIdx] = '\0';
          } else {
            LCD.noBlink();
            entering = false;
            if (wasConnected) begin(); // Reconnect if canceled
          }
          Buzzer.beep();
          redraw = true;
        }
      }
      delay(10);
    }
  }
};

#endif

