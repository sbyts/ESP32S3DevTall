#include "web_api.h"
#include "web_ui.h"
#include "../config/config.h"
#include "../system/sys_logger.h"
#include <WiFi.h>
#include <ArduinoJson.h>

static bool checkAuth(AsyncWebServerRequest* req, NetManager& net)
{
    if (!req->authenticate(net.getAdminUser().c_str(), net.getAdminPass().c_str()))
    {
        req->requestAuthentication();
        return false;
    }
    return true;
}

void registerWebApiRoutes(AsyncWebServer& server, NetManager& net)
{
    // Serve embedded dark-mode SPA (protected by HTTP Basic Auth)
    server.on("/", HTTP_GET, [&net](AsyncWebServerRequest *req) {
        if (!checkAuth(req, net)) return;
        req->send_P(200, "text/html", INDEX_HTML);
    });

    // Live hardware telemetry, lighting state, Climate Station metrics, and 12-entry ring log
    server.on("/api/telemetry", HTTP_GET, [&net](AsyncWebServerRequest *req) {
        if (!checkAuth(req, net)) return;

        LampState* st = net.getLampState();
        JsonDocument doc;
        doc["on"]            = st->isLampOn;
        doc["mode"]          = st->colorMode;
        doc["bri"]           = (int)roundf(st->brightness * 100.0f);
        doc["touch"]         = st->touchDelta;
        doc["sync"]          = st->stationSync;
        doc["ovrEnabled"]    = st->manualOverrideEnabled;
        doc["ovrActive"]     = st->overrideActive;
        doc["scene"]         = st->activeScene;
        doc["stationOnline"] = net.isStationOnline();
        doc["extLux"]        = st->extLux;
        doc["extTemp"]       = isnan(st->extTemp) ? -999.0f : st->extTemp;
        doc["extHum"]        = isnan(st->extHum)  ? -999.0f : st->extHum;
        doc["extPresent"]    = st->extPresent;
        doc["apMode"]        = net.isApMode();
        doc["ssid"]          = net.getConnectedSsid();
        doc["rssi"]          = net.isApMode() ? 0 : WiFi.RSSI();
        doc["ip"]            = net.isApMode() ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
        doc["freeHeap"]      = ESP.getFreeHeap();
        doc["minHeap"]       = ESP.getMinFreeHeap();
        doc["temp"]          = temperatureRead();
        doc["uptime"]        = millis() / 1000;
        doc["time"]          = net.getFormattedTime();

        JsonArray logs = doc["logs"].to<JsonArray>();
        size_t count = sysLog.getCount();
        for (size_t i = 0; i < count; i++) {
            const LogEntry& e = sysLog.getEntry(i);
            JsonObject item = logs.add<JsonObject>();
            item["t"] = e.timestampSec;
            item["l"] = e.level;
            item["m"] = e.message;
        }

        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    // Clear ring-buffer diagnostic log
    server.on("/api/logs/clear", HTTP_POST, [&net](AsyncWebServerRequest *req) {
        if (!checkAuth(req, net)) return;
        sysLog.clear();
        LOG_I("System log cleared via Web UI");
        req->send(200, "application/json", "{\"ok\":true}");
    });

    // Apply lighting state, operating mode, and Manual Override changes from Web UI
    server.on("/api/control", HTTP_POST, [](AsyncWebServerRequest *req) {}, nullptr,
              [&net](AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
        if (!checkAuth(req, net)) return;

        JsonDocument doc;
        if (!deserializeJson(doc, data, len)) {
            LampState* st = net.getLampState();

            if (doc["sync"].is<bool>()) {
                net.setStationSync(doc["sync"]);
            }
            if (doc["ovrEnabled"].is<bool>()) {
                net.setManualOverrideEnabled(doc["ovrEnabled"]);
            }
            if (doc["resetOverride"].is<bool>() && doc["resetOverride"].as<bool>()) {
                net.clearManualOverride();
                LOG_I("Manual override lock cleared via Web UI");
            }

            bool lightChanged = false;
            if (doc["on"].is<bool>()) {
                st->isLampOn = doc["on"];
                net.cancelAutoOffTimer();
                lightChanged = true;
            }
            if (doc["mode"].is<int>()) {
                st->colorMode = constrain((int)doc["mode"], 1, 3);
                lightChanged = true;
            }
            if (doc["bri"].is<int>()) {
                st->brightness = constrain((int)doc["bri"], 10, 100) / 100.0f;
                lightChanged = true;
            }

            if (lightChanged) {
                net.triggerManualOverride();
                LOG_I("Web UI -> %s | M%u | %d%%",
                      st->isLampOn ? "ON" : "OFF",
                      st->colorMode,
                      (int)roundf(st->brightness * 100.0f));
            }
        }
        req->send(200, "application/json", "{\"ok\":true}");
    });

    // Read stored 6-slot Wi-Fi credentials and hostname
    server.on("/api/config", HTTP_GET, [&net](AsyncWebServerRequest *req) {
        if (!checkAuth(req, net)) return;

        Preferences& prefs = net.getPrefs();
        JsonDocument doc;
        doc["host"] = net.getHostname();
        JsonArray nets = doc["nets"].to<JsonArray>();
        for (int i = 0; i < WIFI_MAX_SLOTS; i++) {
            JsonObject obj = nets.add<JsonObject>();
            obj["ssid"] = prefs.getString(("ssid_" + String(i)).c_str(), "");
            obj["pass"] = prefs.getString(("pass_" + String(i)).c_str(), "");
        }
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    // Persist Wi-Fi slots, hostname, and Web/OTA password to NVS
    server.on("/api/save", HTTP_POST, [](AsyncWebServerRequest *req) {}, nullptr,
              [&net](AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
        if (!checkAuth(req, net)) return;

        JsonDocument doc;
        if (!deserializeJson(doc, data, len)) {
            Preferences& prefs = net.getPrefs();
            JsonArray nets = doc["nets"].as<JsonArray>();
            for (int i = 0; i < WIFI_MAX_SLOTS && i < (int)nets.size(); i++) {
                prefs.putString(("ssid_" + String(i)).c_str(), nets[i]["ssid"].as<String>());
                prefs.putString(("pass_" + String(i)).c_str(), nets[i]["pass"].as<String>());
            }
            String newPass = doc["pass"].as<String>();
            if (newPass.length() >= 4) prefs.putString("admin_pass", newPass);

            String newHost = doc["host"].as<String>();
            if (newHost.length() >= 2) prefs.putString("hostname", newHost);

            LOG_W("Network config saved, rebooting...");
            req->send(200, "application/json", "{\"saved\":true}");
            delay(600);
            ESP.restart();
        } else {
            req->send(400, "application/json", "{\"error\":\"bad json\"}");
        }
    });
}
