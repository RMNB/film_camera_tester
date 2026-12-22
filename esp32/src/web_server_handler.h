#pragma once

#ifndef _WEB_SERVER_HANDLER_H
#define _WEB_SERVER_HANDLER_H

#include "mode_manager.h"
#include "result.h"
#include "light_unit_socket.h"
#include "settings.h"
#include "wifi_handler.h"
#include "web_ui.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>
#include <WiFi.h>

extern ModeManager ModeMgr;

class WebServerHandler {
public:
  static void begin() {
    if (_server != nullptr)
      return;

    if (WiFi.getMode() == WIFI_OFF)
      return;

    _server = new AsyncWebServer(80);
    _ws = new AsyncWebSocket("/ws");

    _ws->onEvent(onWsEvent);
    _server->addHandler(_ws);

    // CORS
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods",
                                         "GET, POST, OPTIONS");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers",
                                         "Content-Type");

    _server->on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
      AsyncWebServerResponse *response = request->beginChunkedResponse("text/html", [](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
          size_t len = strlen_P(WEB_UI_HTML);
          if (index >= len) return 0;
          size_t sendLen = (len - index) > maxLen ? maxLen : (len - index);
          memcpy_P(buffer, WEB_UI_HTML + index, sendLen);
          return sendLen;
      });
      request->send(response);
    });

    // Captive portal detection routes
    _server->on("/generate_204", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->redirect("http://192.168.4.1/");
    });
    _server->on("/hotspot-detect.html", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->redirect("http://192.168.4.1/");
    });
    _server->on("/canonical.html", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->redirect("http://192.168.4.1/");
    });
    _server->on("/connecttest.txt", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->redirect("http://192.168.4.1/");
    });
    _server->on("/ncsi.txt", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->redirect("http://192.168.4.1/");
    });

    // Wi-Fi network scanning API
    _server->on("/api/wifi/scan", HTTP_GET, [](AsyncWebServerRequest *request) {
      int n = WiFi.scanComplete();
      if (n == -2) {
        WiFi.scanNetworks(true);
        request->send(202, "application/json", "{\"status\":\"scanning\"}");
      } else if (n == -1) {
        request->send(202, "application/json", "{\"status\":\"scanning\"}");
      } else {
        JsonDocument doc;
        JsonArray array = doc.to<JsonArray>();
        for (int i = 0; i < n; ++i) {
          JsonObject item = array.add<JsonObject>();
          item["ssid"] = WiFi.SSID(i);
          item["rssi"] = WiFi.RSSI(i);
          item["secure"] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
        }
        WiFi.scanDelete();
        WiFi.scanNetworks(true);
        String output;
        serializeJson(doc, output);
        request->send(200, "application/json", output);
      }
    });

    // Wi-Fi credentials provisioning API
    _server->on(
      "/api/wifi/connect", HTTP_POST,
      [](AsyncWebServerRequest *request) {},
      NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, data, len);
        if (err || !doc["ssid"].is<const char *>()) {
          request->send(400, "application/json", "{\"error\":\"Invalid request\"}");
          return;
        }
        const char *ssid = doc["ssid"];
        const char *pass = doc["password"] | "";
        WiFiHandler::queueConnect(ssid, pass);
        request->send(200, "application/json", "{\"status\":\"connecting\"}");
      }
    );

    // Export all persistent settings and LEDC calibration tables as JSON (excludes Wi-Fi credentials)
    _server->on("/api/settings/export", HTTP_GET, [](AsyncWebServerRequest *request) {
      JsonDocument doc;
      doc["schema_version"] = 1;
      doc["firmware"] = SRT_FIRMWARE_VERSION;

      JsonObject s = doc["settings"].to<JsonObject>();
      s["mode"] = Settings::Mode.value;
      s["sound"] = Settings::Sound.value;
      s["speeds"] = Settings::Speeds.value;
      s["series"] = Settings::Series.value;
      s["frame_width"] = Settings::FrameWidth.value;
      s["frame_height"] = Settings::FrameHeight.value;
      s["k_value"] = Settings::KValue.value;
      s["k12_exposure"] = Settings::K12Exposure.value;
      s["k14_exposure"] = Settings::K14Exposure.value;
      s["k12_shifted_exposure"] = Settings::K12ShiftedExposure.value;
      s["k14_shifted_exposure"] = Settings::K14ShiftedExposure.value;
      s["ev_shift"] = Settings::EVShift.value;
      s["opening_balance"] = Settings::OpeningBalance.value;
      s["closing_balance"] = Settings::ClosingBalance.value;
      s["scroll_direction"] = Settings::ScrollDirection.value;
      s["sensor_type"] = Settings::SensorType.value;
      s["simple_type"] = Settings::SimpleType.value;
      s["focal_math"] = Settings::FocalMath.value;

      JsonArray k12 = doc["k12_ledc"].to<JsonArray>();
      for (int i = 0; i < LIGHT_UNIT_TABLE_SIZE; i++) {
        JsonObject stop = k12.add<JsonObject>();
        stop["freq"] = Settings::K12LEDC.value.stops[i].freq;
        stop["duty"] = Settings::K12LEDC.value.stops[i].duty;
        stop["bits"] = Settings::K12LEDC.value.stops[i].bits;
      }

      JsonArray k14 = doc["k14_ledc"].to<JsonArray>();
      for (int i = 0; i < LIGHT_UNIT_TABLE_SIZE; i++) {
        JsonObject stop = k14.add<JsonObject>();
        stop["freq"] = Settings::K14LEDC.value.stops[i].freq;
        stop["duty"] = Settings::K14LEDC.value.stops[i].duty;
        stop["bits"] = Settings::K14LEDC.value.stops[i].bits;
      }

      String output;
      serializeJsonPretty(doc, output);
      AsyncWebServerResponse *response = request->beginResponse(200, "application/json", output);
      response->addHeader("Content-Disposition", "attachment; filename=\"fct_settings_backup.json\"");
      request->send(response);
    });

    // Import persistent settings and LEDC calibration tables from JSON backup
    _server->on(
      "/api/settings/import", HTTP_POST,
      [](AsyncWebServerRequest *request) {},
      NULL,
      [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
        if (ModeMgr.is_runing()) {
          if (index + len == total) {
            request->send(409, "application/json", "{\"error\":\"Stop active test before importing settings\"}");
          }
          return;
        }
        if (total == 0 || total > 8192) {
          if (index + len == total) {
            request->send(400, "application/json", "{\"error\":\"Backup file size invalid (max 8 KB)\"}");
          }
          return;
        }
        if (index == 0) {
          String *buf = new String();
          buf->reserve(total);
          request->_tempObject = buf;
        }
        String *buf = static_cast<String *>(request->_tempObject);
        if (!buf) {
          if (index + len == total) {
            request->send(500, "application/json", "{\"error\":\"Out of memory\"}");
          }
          return;
        }
        buf->concat(reinterpret_cast<const char *>(data), len);

        if (index + len != total) {
          return;
        }

        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, *buf);
        delete buf;
        request->_tempObject = nullptr;

        if (err) {
          request->send(400, "application/json", "{\"error\":\"Invalid JSON file\"}");
          return;
        }
        if ((doc["schema_version"] | 0) != 1) {
          request->send(400, "application/json", "{\"error\":\"Unsupported backup schema_version\"}");
          return;
        }

        // Validate LEDC tables before writing anything to NVS
        auto parseLedcTable = [](JsonArray arr, LEDCTable &out) -> bool {
          if (arr.size() != LIGHT_UNIT_TABLE_SIZE) return false;
          for (int i = 0; i < LIGHT_UNIT_TABLE_SIZE; i++) {
            uint32_t freq = arr[i]["freq"] | 0;
            uint32_t duty = arr[i]["duty"] | 0;
            uint8_t bits = arr[i]["bits"] | 0;
            if (freq == 0 || bits < 1 || bits > 15) return false;
            uint32_t maxDuty = (1UL << bits) - 1;
            if (duty > maxDuty) duty = maxDuty;
            out.stops[i] = {freq, duty, bits};
          }
          return true;
        };

        LEDCTable k12Table = Settings::K12LEDC.value;
        LEDCTable k14Table = Settings::K14LEDC.value;
        bool hasK12 = doc["k12_ledc"].is<JsonArray>();
        bool hasK14 = doc["k14_ledc"].is<JsonArray>();
        if (hasK12 && !parseLedcTable(doc["k12_ledc"].as<JsonArray>(), k12Table)) {
          request->send(400, "application/json", "{\"error\":\"Invalid k12_ledc calibration table\"}");
          return;
        }
        if (hasK14 && !parseLedcTable(doc["k14_ledc"].as<JsonArray>(), k14Table)) {
          request->send(400, "application/json", "{\"error\":\"Invalid k14_ledc calibration table\"}");
          return;
        }

        if (doc["settings"].is<JsonObject>()) {
          JsonObject s = doc["settings"].as<JsonObject>();
          if (!s["mode"].isNull()) Settings::Mode.update((byte)(s["mode"].as<int>()));
          if (!s["sound"].isNull()) Settings::Sound.update((byte)(s["sound"].as<int>()));
          if (!s["speeds"].isNull()) Settings::Speeds.update((byte)(s["speeds"].as<int>()));
          if (!s["series"].isNull()) Settings::Series.update((byte)(s["series"].as<int>()));
          if (!s["frame_width"].isNull()) Settings::FrameWidth.update((byte)(s["frame_width"].as<int>()));
          if (!s["frame_height"].isNull()) Settings::FrameHeight.update((byte)(s["frame_height"].as<int>()));
          if (!s["k_value"].isNull()) Settings::KValue.update((byte)(s["k_value"].as<int>()));
          if (!s["k12_exposure"].isNull()) Settings::K12Exposure.update(s["k12_exposure"].as<unsigned long>());
          if (!s["k14_exposure"].isNull()) Settings::K14Exposure.update(s["k14_exposure"].as<unsigned long>());
          if (!s["k12_shifted_exposure"].isNull()) Settings::K12ShiftedExposure.update(s["k12_shifted_exposure"].as<unsigned long>());
          if (!s["k14_shifted_exposure"].isNull()) Settings::K14ShiftedExposure.update(s["k14_shifted_exposure"].as<unsigned long>());
          if (!s["ev_shift"].isNull()) Settings::EVShift.update((byte)(s["ev_shift"].as<int>()));
          if (!s["opening_balance"].isNull()) Settings::OpeningBalance.update((byte)(s["opening_balance"].as<int>()));
          if (!s["closing_balance"].isNull()) Settings::ClosingBalance.update((byte)(s["closing_balance"].as<int>()));
          if (!s["scroll_direction"].isNull()) Settings::ScrollDirection.update((byte)(s["scroll_direction"].as<int>()));
          if (!s["sensor_type"].isNull()) Settings::SensorType.update((byte)(s["sensor_type"].as<int>()));
          if (!s["simple_type"].isNull()) Settings::SimpleType.update((byte)(s["simple_type"].as<int>()));
          if (!s["focal_math"].isNull()) Settings::FocalMath.update((byte)(s["focal_math"].as<int>()));
        }

        if (hasK12) Settings::K12LEDC.update(k12Table);
        if (hasK14) Settings::K14LEDC.update(k14Table);

        _pending_reload = true;
        request->send(200, "application/json", "{\"status\":\"ok\"}");
      }
    );

    // Browser-based Firmware Update (Web OTA)
    _server->on(
      "/api/ota/upload", HTTP_POST,
      [](AsyncWebServerRequest *request) {
        if (_ota_aborted || Update.hasError()) {
          JsonDocument errDoc;
          errDoc["error"] = _ota_error.length() > 0 ? _ota_error : String(Update.errorString());
          String errOut;
          serializeJson(errDoc, errOut);
          AsyncWebServerResponse *resp = request->beginResponse(400, "application/json", errOut);
          resp->addHeader("Connection", "close");
          request->send(resp);
          return;
        }
        _reboot_at = millis() + 600;
        _pending_reboot = true;
        AsyncWebServerResponse *resp = request->beginResponse(200, "application/json", "{\"status\":\"ok\"}");
        resp->addHeader("Connection", "close");
        request->send(resp);
      },
      [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
        if (index == 0) {
          _ota_error = "";
          _ota_aborted = false;
          if (ModeMgr.is_runing()) {
            _ota_error = "Stop active test before updating firmware";
            _ota_aborted = true;
            return;
          }
          if (len == 0 || data[0] != 0xE9) {
            _ota_error = "Invalid ESP32 firmware file (.bin header mismatch)";
            _ota_aborted = true;
            return;
          }
          if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
            _ota_error = Update.errorString();
            _ota_aborted = true;
            return;
          }
        }
        if (_ota_aborted) {
          return;
        }
        if (len > 0) {
          if (Update.write(data, len) != len) {
            _ota_error = Update.errorString();
            _ota_aborted = true;
            Update.abort();
            return;
          }
        }
        if (final) {
          if (!Update.end(true)) {
            _ota_error = Update.errorString();
            _ota_aborted = true;
          }
        }
      }
    );

    _server->onNotFound([](AsyncWebServerRequest *request) {
      if (request->method() == HTTP_OPTIONS) {
        request->send(200);
      } else if (WiFiHandler::isApMode()) {
        request->redirect("http://192.168.4.1/");
      } else {
        request->send(404, "text/plain", "Not found");
      }
    });

    _server->begin();
  }

  static void end() {
    if (_server == nullptr)
      return;
    _server->end();
    delete _server;
    _server = nullptr;
    if (_ws != nullptr) {
      _ws = nullptr;
    }
  }

  // Menu-safe background WebSocket service: keeps browser ONLINE (pings, client cleanup,
  // initial status/settings sync on connect/refresh, OTA reboot) without executing
  // mode-changing commands (_pending_start/_stop/_calibrate/_reload) mid-menu.
  static void serviceKeepalive() {
    if (_pending_reboot && (long)(millis() - _reboot_at) >= 0) {
      _pending_reboot = false;
      ESP.restart();
    }

    if (_ws == nullptr)
      return;

    _ws->cleanupClients();

    // Lightweight keepalive ping for browser ONLINE/OFFLINE watchdog (no JSON allocation)
    unsigned long pingInterval = ModeMgr.is_runing() ? WS_PING_RUNNING_MS : WS_PING_IDLE_MS;
    if (_ws->count() > 0 && (millis() - _last_ping >= pingInterval)) {
      _last_ping = millis();
      _ws->textAll("{\"type\":\"ping\"}");
    }

    if (_pending_status) {
      _pending_status = false;
      broadcastSettings();
      broadcastStatus();
    }
  }

  static void loop() {
    serviceKeepalive();

    if (_ws == nullptr)
      return;

    // On-demand ADC diagnostics broadcast (only when Diagnostics tab is open & idle)
    static unsigned long lastDiagTick = 0;
    if (_diagnostics_active && !ModeMgr.is_runing() && (millis() - lastDiagTick >= 500)) {
      lastDiagTick = millis();
      broadcastStatus();
    }

    static unsigned long lastFpDiag = 0;
    if (_fp_diag_active && !ModeMgr.is_runing() && (millis() - lastFpDiag > 100)) {
      lastFpDiag = millis();
      broadcastFpDiag();
    }

    // Process queued async web actions (only when back in main loop, never mid-menu)
    if (_pending_start) {
      _pending_start = false;
      ModeMgr.start();
    }
    if (_pending_stop) {
      _pending_stop = false;
      ModeMgr.stop();
    }
    if (_pending_calibrate) {
      _pending_calibrate = false;
      ModeMgr.calibrate();
    }
    if (_pending_reload) {
      _pending_reload = false;
      if (ModeMgr.is_runing()) {
        ModeMgr.stop();
      }
      broadcastSettings();
      ModeMgr.set_mode((ModeID)Settings::Mode.value);
    }
  }

  static void broadcastStatus(bool new_measurement = false) {
    if (_ws == nullptr || _ws->count() == 0)
      return;

    JsonDocument doc;
    doc["type"] = "status";
    if (new_measurement) {
      doc["new_measurement"] = true;
    }
    doc["mode"] = (int)ModeMgr.mode_id;
    doc["running"] = ModeMgr.is_runing();
    doc["connected"] = WiFi.status() == WL_CONNECTED;
    doc["ap_mode"] = WiFiHandler::isApMode();
    doc["ip"] = WiFiHandler::isApMode() ? "192.168.4.1" : WiFi.localIP().toString();
    doc["wifi_ssid"] = WiFiHandler::currentSsid();

    // Live Socket & ADC Diagnostics (only broadcast when diagnostics tab is active, idle, and throttled to >=500ms)
    if (_diagnostics_active && !ModeMgr.is_runing()) {
      unsigned long now = millis();
      if (now - _last_diag_broadcast >= 500) {
        _last_diag_broadcast = now;
        doc["adc_socket_a"] = SocketA.last_adc();
        doc["adc_socket_b"] = SocketB.last_adc();
        doc["adc_light_unit"] = LightSource.last_adc();
      }
    }
    doc["socket_a_connected"] = SocketA.connected();
    doc["socket_b_connected"] = SocketB.connected();
    doc["light_unit_connected"] = LightSource.connected();
    if (SocketA.connected()) {
      doc["socket_a_name"] = (SocketA.device_id() == DeviceID::SENSOR_FP1) ? "FP Sensor V1 (1.0k)" :
                             ((SocketA.device_id() == DeviceID::SENSOR_FP2) ? "FP Sensor V2 (1.2k)" :
                             ((SocketA.device_id() == DeviceID::SENSOR_DOT) ? "Dot Sensor (2.0k)" :
                             ((SocketA.device_id() == DeviceID::SENSOR_LASER) ? "Laser Sensor (2.7k)" : "Sensor Detected")));
    }
    if (SocketB.connected()) {
      doc["socket_b_name"] = (SocketB.device_id() == DeviceID::SENSOR_EXP) ? "Exposure Sensor (4.7k)" :
                             ((SocketB.device_id() == DeviceID::SENSOR_FLASH) ? "Flash Sensor (6.8k)" : "Sensor Detected");
    }

    if (ModeMgr.mode && ModeMgr.mode->result) {
      Result *res = ModeMgr.mode->result;
      doc["tests_taken"] = res->tests_taken;
      doc["total_tests"] = res->num_of_tests;

      if (ModeMgr.mode->selector) {
        doc["selector_selected"] = ModeMgr.mode->selector->selected;
      }

      // Safety check: ensure result has data before calling to_web_json
      if (res->tests_taken >= 0) {
        JsonObject resultObj = doc["result"].to<JsonObject>();
        res->to_web_json(resultObj);
      }
    }

    String response;
    serializeJson(doc, response);
    _ws->textAll(response);
    _last_ping = millis();
  }

  static void broadcastSettings() {
    if (_ws == nullptr || _ws->count() == 0)
      return;

    JsonDocument doc;
    doc["type"] = "settings";
    doc["running"] = ModeMgr.is_runing();
    doc["mode"] = Settings::Mode.value;
    doc["sound"] = Settings::Sound.value;
    doc["speeds"] = Settings::Speeds.value;
    doc["series"] = Settings::Series.value;
    doc["frameWidth"] = Settings::FrameWidth.value;
    doc["frameHeight"] = Settings::FrameHeight.value;
    doc["kValue"] = Settings::KValue.value;
    doc["evShift"] = Settings::EVShift.value;
    doc["openingBalance"] = Settings::OpeningBalance.value;
    doc["closingBalance"] = Settings::ClosingBalance.value;
    doc["scroll"] = Settings::ScrollDirection.value;
    doc["sensorType"] = Settings::SensorType.value;
    doc["simpleType"] = Settings::SimpleType.value;
    doc["focalMath"] = Settings::FocalMath.value;
    doc["focalPwmMode"] = Settings::FocalPWMMode.value;
    doc["focalPwmBits"] = Settings::FocalPWMBits.value;
    doc["focalPwmFreq"] = Settings::FocalPWMFreq.value;
    doc["focalPwmDuty"] = Settings::FocalPWMDuty.value;

    JsonArray k12 = doc["k12_ledc"].to<JsonArray>();
    for (int i=0; i<LIGHT_UNIT_TABLE_SIZE; i++) {
        JsonObject obj = k12.add<JsonObject>();
        obj["freq"] = Settings::K12LEDC.value.stops[i].freq;
        obj["duty"] = Settings::K12LEDC.value.stops[i].duty;
        obj["bits"] = Settings::K12LEDC.value.stops[i].bits;
    }
    JsonArray k14 = doc["k14_ledc"].to<JsonArray>();
    for (int i=0; i<LIGHT_UNIT_TABLE_SIZE; i++) {
        JsonObject obj = k14.add<JsonObject>();
        obj["freq"] = Settings::K14LEDC.value.stops[i].freq;
        obj["duty"] = Settings::K14LEDC.value.stops[i].duty;
        obj["bits"] = Settings::K14LEDC.value.stops[i].bits;
    }

    String response;
    serializeJson(doc, response);
    _ws->textAll(response);
    _last_ping = millis();
  }

  static void broadcastFpDiag() {
    if (_ws == nullptr || _ws->count() == 0)
      return;
    int dark_state = (Settings::SensorType.value == 0) ? HIGH : LOW;
    int r1 = digitalRead(SOCKET_A_SENSOR_PIN_1);
    int r2 = digitalRead(SOCKET_A_SENSOR_PIN_2);
    int r3 = digitalRead(SOCKET_A_SENSOR_PIN_3);
    char buf[128];
    snprintf(buf, sizeof(buf),
             "{\"type\":\"fp_diag\",\"s1\":%s,\"s2\":%s,\"s3\":%s,\"r1\":%d,\"r2\":%d,\"r3\":%d}",
             (r1 != dark_state) ? "true" : "false",
             (r2 != dark_state) ? "true" : "false",
             (r3 != dark_state) ? "true" : "false",
             r1, r2, r3);
    _ws->textAll(buf);
    _last_ping = millis();
  }

private:
  static void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
                        AwsEventType type, void *arg, uint8_t *data,
                        size_t len) {
    if (type == WS_EVT_CONNECT) {
      Serial.printf("WebSocket client #%u connected from %s\n", client->id(),
                    client->remoteIP().toString().c_str());
      // Defer initial settings & status broadcast safely to main loop()
      _pending_status = true;
    } else if (type == WS_EVT_DISCONNECT) {
      Serial.printf("WebSocket client #%u disconnected\n", client->id());
      if (server->count() <= 1) {
        _diagnostics_active = false;
        _fp_diag_active = false;
        if (_fp_light_active) {
          LightSource.off();
          _fp_light_active = false;
        }
      }
    } else if (type == WS_EVT_DATA) {
      handleWsData(arg, data, len);
    }
  }

  static void handleWsData(void *arg, uint8_t *data, size_t len) {
    AwsFrameInfo *info = (AwsFrameInfo *)arg;
    if (info->final && info->index == 0 && info->len == len &&
        info->opcode == WS_TEXT) {
      JsonDocument doc;
      deserializeJson(doc, data);

      if (doc["command"].is<String>()) {
        String cmd = doc["command"];
        if (cmd == "start")
          _pending_start = true;
        else if (cmd == "stop")
          _pending_stop = true;
        else if (cmd == "calibrate")
          _pending_calibrate = true;
        else if (cmd == "start_diagnostics") {
          _diagnostics_active = true;
          _last_diag_broadcast = 0;
          _pending_status = true;
        } else if (cmd == "stop_diagnostics") {
          _diagnostics_active = false;
        } else if (cmd == "start_fp_diag") {
          _fp_diag_active = true;
          broadcastFpDiag();
        } else if (cmd == "stop_fp_diag") {
          _fp_diag_active = false;
          if (_fp_light_active) {
            LightSource.off();
            _fp_light_active = false;
          }
        } else if (cmd == "fp_light_on") {
          LightSource.on();
          _fp_light_active = true;
        } else if (cmd == "fp_light_off") {
          LightSource.off();
          _fp_light_active = false;
        } else if (cmd == "preview_ledc") {
          uint32_t freq = doc["freq"];
          uint32_t duty = doc["duty"];
          uint8_t bits = doc["bits"];
          
          uint32_t max_duty = (1 << bits) - 1;
          if (duty > max_duty) {
             duty = max_duty;
          }

          if (!LightSource.setRawPWM(freq, duty, bits)) {
              LightSource.fanOff();
          } else {
              LightSource.fanOn();
          }
        } else if (cmd == "stop_preview") {
          LightSource.lightOff();
          LightSource.fanOff();
        } else if (cmd == "save_ledc") {
          LEDCTable k12 = Settings::K12LEDC.value;
          LEDCTable k14 = Settings::K14LEDC.value;
          JsonArray arr12 = doc["k12_ledc"];
          JsonArray arr14 = doc["k14_ledc"];
          if (!arr12.isNull() && !arr14.isNull() && arr12.size() == LIGHT_UNIT_TABLE_SIZE && arr14.size() == LIGHT_UNIT_TABLE_SIZE) {
            for (int i=0; i<LIGHT_UNIT_TABLE_SIZE; i++) {
              k12.stops[i].freq = arr12[i]["freq"];
              k12.stops[i].duty = arr12[i]["duty"];
              k12.stops[i].bits = arr12[i]["bits"];
              k14.stops[i].freq = arr14[i]["freq"];
              k14.stops[i].duty = arr14[i]["duty"];
              k14.stops[i].bits = arr14[i]["bits"];
            }
            Settings::K12LEDC.update(k12);
            Settings::K14LEDC.update(k14);
            _pending_reload = true;
          }
        }
      } else if (doc["setting"].is<String>()) {
        String name = doc["setting"];

        if (name == "focalPwmMode") {
          Settings::FocalPWMMode.update(doc["value"].as<byte>());
          _pending_status = true;
        } else if (name == "focalPwmBits") {
          uint8_t bits = doc["value"].as<uint8_t>();
          if (bits > 20) bits = 20;
          if (bits < 1) bits = 1;
          Settings::FocalPWMBits.update(bits);
          uint32_t max_duty = (1ULL << bits) - 1;
          if (Settings::FocalPWMDuty.value > max_duty) {
            Settings::FocalPWMDuty.update(max_duty);
          }
          _pending_status = true;
        } else if (name == "focalPwmFreq") {
          uint32_t freq = doc["value"].as<uint32_t>();
          if (freq < 1) freq = 1;
          Settings::FocalPWMFreq.update(freq);
          _pending_status = true;
        } else if (name == "focalPwmDuty") {
          uint32_t duty = doc["value"].as<uint32_t>();
          uint32_t max_duty = (1ULL << Settings::FocalPWMBits.value) - 1;
          if (duty > max_duty) duty = max_duty;
          Settings::FocalPWMDuty.update(duty);
          _pending_status = true;
        } else {
          byte val = doc["value"];

          if (name == "mode") {
            if (!ModeMgr.is_runing()) {
              Settings::Mode.update(val);
              _pending_reload = true;
            }
          } else if (name == "series") {
            if (!ModeMgr.is_runing()) {
              Settings::Series.update(val);
              _pending_reload = true;
            }
          } else if (name == "speeds") {
            if (!ModeMgr.is_runing()) {
              Settings::Speeds.update(val);
              _pending_reload = true;
            }
          } else if (name == "sound") {
            Settings::Sound.update(val);
            _pending_status = true;
          } else if (name == "frameWidth") {
            Settings::FrameWidth.update(val);
            _pending_status = true;
          } else if (name == "frameHeight") {
            Settings::FrameHeight.update(val);
            _pending_status = true;
          } else if (name == "kValue") {
            Settings::KValue.update(val);
            // Core 0 WebSocket callback: defer LCD redraw safely to Core 1 ModeMgr.update()
            if (ModeMgr.mode && ModeMgr.mode->result) {
              ModeMgr.mode->result->invalidate_lcd();
            }
            _pending_status = true;
          } else if (name == "evShift") {
            Settings::EVShift.update(val);
            // Core 0 WebSocket callback: defer LCD redraw safely to Core 1 ModeMgr.update()
            if (ModeMgr.mode && ModeMgr.mode->result) {
              ModeMgr.mode->result->invalidate_lcd();
            }
            _pending_status = true;
          } else if (name == "openingBalance") {
            Settings::OpeningBalance.update(val);
            _pending_status = true;
          } else if (name == "closingBalance") {
            Settings::ClosingBalance.update(val);
            _pending_status = true;
          } else if (name == "scroll") {
            Settings::ScrollDirection.update(val);
            _pending_status = true;
          } else if (name == "sensorType") {
            if (!ModeMgr.is_runing()) {
              Settings::SensorType.update(val);
              _pending_reload = true;
            }
          } else if (name == "simpleType") {
            Settings::SimpleType.update(val);
            _pending_status = true;
          } else if (name == "focalMath") {
            Settings::FocalMath.update(val);
            _pending_status = true;
          } else if (name == "evOutput") {
            if (ModeMgr.mode && ModeMgr.mode->selector) {
              ModeMgr.mode->selector->selected = val;
              if (ModeMgr.mode->result) {
                ModeMgr.mode->result->selected_item = ModeMgr.mode->selector->selected_item();
                // Core 0 WebSocket callback: defer LCD redraw safely to Core 1 ModeMgr.update()
                ModeMgr.mode->result->invalidate_lcd();
              }
            }
            _pending_status = true;
          }
        }
      }
    }
  }

  static AsyncWebServer *_server;
  static AsyncWebSocket *_ws;

  static volatile bool _pending_start;
  static volatile bool _pending_stop;
  static volatile bool _pending_calibrate;
  static volatile bool _pending_reload;
  static volatile bool _pending_status;
  static volatile bool _diagnostics_active;
  static constexpr unsigned long WS_PING_IDLE_MS = 10000;
  static constexpr unsigned long WS_PING_RUNNING_MS = 60000;
  static unsigned long _last_ping;
  static unsigned long _last_diag_broadcast;
  static volatile bool _fp_diag_active;
  static volatile bool _fp_light_active;
  static volatile bool _pending_reboot;
  static unsigned long _reboot_at;
  static volatile bool _ota_aborted;
  static String _ota_error;
};

#ifdef MAIN_CPP
AsyncWebServer *WebServerHandler::_server = nullptr;
AsyncWebSocket *WebServerHandler::_ws = nullptr;
volatile bool WebServerHandler::_pending_start = false;
volatile bool WebServerHandler::_pending_stop = false;
volatile bool WebServerHandler::_pending_calibrate = false;
volatile bool WebServerHandler::_pending_reload = false;
volatile bool WebServerHandler::_pending_status = false;
volatile bool WebServerHandler::_diagnostics_active = false;
unsigned long WebServerHandler::_last_ping = 0;
unsigned long WebServerHandler::_last_diag_broadcast = 0;
volatile bool WebServerHandler::_fp_diag_active = false;
volatile bool WebServerHandler::_fp_light_active = false;
volatile bool WebServerHandler::_pending_reboot = false;
unsigned long WebServerHandler::_reboot_at = 0;
volatile bool WebServerHandler::_ota_aborted = false;
String WebServerHandler::_ota_error = "";
#endif

#endif

