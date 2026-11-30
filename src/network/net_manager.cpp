#include "net_manager.h"
#include "web_api.h"
#include "link_api.h"
#include "../config/config.h"
#include "../system/sys_logger.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <time.h>

NetManager netManager;

// Default credentials for initial bootstrap (override via Web UI)
static const char *DEFAULT_SSID = "YOUR_WIFI_SSID";
static const char *DEFAULT_PASS = "YOUR_WIFI_PASSWORD";

// Background Wi-Fi health check timer
static unsigned long lastWifiCheckMs = 0;
static constexpr unsigned long WIFI_WATCHDOG_INTERVAL_MS = 15000;

void NetManager::begin(LampState *statePtr)
{
    _lampState = statePtr;

    _prefs.begin("ridy_net", false);
    _adminUser = DEFAULT_ADMIN_USER;
    _adminPass = _prefs.getString("admin_pass", DEFAULT_ADMIN_PASS);
    _hostname  = _prefs.getString("hostname", DEFAULT_HOSTNAME);

    if (_lampState)
    {
        _lampState->stationSync           = _prefs.getBool("station_sync", true);
        _lampState->manualOverrideEnabled = _prefs.getBool("man_ovr", true);
        _lampState->overrideActive        = false;
        strncpy(_lampState->activeScene, "None", sizeof(_lampState->activeScene));
    }

    if (_prefs.getString("ssid_0", "").isEmpty() && String(DEFAULT_SSID) != "YOUR_WIFI_SSID")
    {
        _prefs.putString("ssid_0", DEFAULT_SSID);
        _prefs.putString("pass_0", DEFAULT_PASS);
    }

    // Reset radio state cleanly before scanning (prevents post-OTA hang)
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(false, true);
    delay(100);

    WiFi.setAutoReconnect(true);
    WiFi.setSleep(false);
    WiFi.setHostname(_hostname.c_str());

    connectMultiAP();
    setupOTA();

    // Register modular HTTP route handlers
    registerWebApiRoutes(_server, *this);
    registerLinkApiRoutes(_server, *this);

    _server.onNotFound([](AsyncWebServerRequest *req) {
        req->send(404, "text/plain", "Not Found");
    });

    _server.begin();
}

void NetManager::startMdnsService()
{
    MDNS.end();
    if (MDNS.begin(_hostname.c_str()))
    {
        MDNS.addService("http", "tcp", 80);
        MDNS.addServiceTxt("http", "tcp", "device", "ridy-lamp");
    }
}

void NetManager::startNtpSync()
{
    if (_apMode) return;
    configTzTime(NTP_TIMEZONE, NTP_SERVER_1, NTP_SERVER_2);
    _ntpStarted = true;
}

bool NetManager::isTimeSynced() const
{
    time_t now = time(nullptr);
    // Valid epoch threshold (> Jan 1, 2024)
    return now > 1704067200;
}

String NetManager::getFormattedTime() const
{
    if (!isTimeSynced()) return "--:--:--";

    struct tm timeinfo;
    if (!getLocalTime(&timeinfo, 10)) return "--:--:--";

    char buf[16];
    strftime(buf, sizeof(buf), "%H:%M:%S", &timeinfo);
    return String(buf);
}

void NetManager::setStationSync(bool enabled)
{
    if (_lampState)
    {
        _lampState->stationSync = enabled;
        if (!enabled)
        {
            _lampState->overrideActive = false;
        }
    }
    _prefs.putBool("station_sync", enabled);
    if (!enabled)
    {
        cancelAutoOffTimer();
    }
    LOG_I("Operating mode -> %s", enabled ? "CLIMATE STATION SYNC" : "LOCAL STANDALONE");
}

void NetManager::setManualOverrideEnabled(bool enabled)
{
    if (_lampState)
    {
        _lampState->manualOverrideEnabled = enabled;
        if (!enabled)
        {
            _lampState->overrideActive = false;
        }
    }
    _prefs.putBool("man_ovr", enabled);
    LOG_I("Manual Override Lock -> %s", enabled ? "ENABLED" : "DISABLED");
}

void NetManager::triggerManualOverride()
{
    if (!_lampState) return;
    if (_lampState->stationSync && _lampState->manualOverrideEnabled)
    {
        if (!_lampState->overrideActive)
        {
            _lampState->overrideActive = true;
            cancelAutoOffTimer();
            LOG_I("Manual Override -> LOCKED until away");
        }
    }
}

void NetManager::clearManualOverride()
{
    if (_lampState && _lampState->overrideActive)
    {
        _lampState->overrideActive = false;
        LOG_I("Manual Override -> UNLOCKED");
    }
}

bool NetManager::isStationOnline() const
{
    if (!_lampState || _lampState->lastStationRxMs == 0) return false;
    return (millis() - _lampState->lastStationRxMs) < 15000UL;
}

void NetManager::connectMultiAP()
{
    int n = WiFi.scanNetworks();

    int bestSlot = -1;
    int32_t bestRssi = -1000;
    String bestSsid = "";

    for (int slot = 0; slot < WIFI_MAX_SLOTS; slot++)
    {
        String savedSsid = _prefs.getString(("ssid_" + String(slot)).c_str(), "");
        if (savedSsid.isEmpty()) continue;

        for (int i = 0; i < n; i++)
        {
            if (WiFi.SSID(i) == savedSsid && WiFi.RSSI(i) > bestRssi)
            {
                bestRssi = WiFi.RSSI(i);
                bestSlot = slot;
                bestSsid = savedSsid;
            }
        }
    }

    if (bestSlot != -1)
    {
        String bestPass = _prefs.getString(("pass_" + String(bestSlot)).c_str(), "");
        LOG_I("Wi-Fi connecting '%s' (%d dBm)", bestSsid.c_str(), bestRssi);

        WiFi.begin(bestSsid.c_str(), bestPass.c_str());
        unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS)
        {
            delay(250);
        }

        if (WiFi.status() == WL_CONNECTED)
        {
            _apMode = false;
            _wasConnected = true;
            _connectedSsid = bestSsid;
            startMdnsService();
            startNtpSync();

            LOG_I("Wi-Fi OK: %s (%s.local)", WiFi.localIP().toString().c_str(), _hostname.c_str());
            WiFi.scanDelete();
            return;
        }
        LOG_W("Wi-Fi timeout on '%s'", bestSsid.c_str());
    }

    WiFi.scanDelete();
    startFallbackAP();
}

void NetManager::startFallbackAP()
{
    _apMode = true;
    _wasConnected = false;
    _connectedSsid = FALLBACK_AP_SSID;
    WiFi.mode(WIFI_AP);
    WiFi.softAP(FALLBACK_AP_SSID, FALLBACK_AP_PASS);
    startMdnsService();

    LOG_W("Fallback AP '%s' at %s", FALLBACK_AP_SSID, WiFi.softAPIP().toString().c_str());
}

void NetManager::setupOTA()
{
    ArduinoOTA.setHostname(_hostname.c_str());
    ArduinoOTA.setPassword(_adminPass.c_str());

    ArduinoOTA.onStart([]() { LOG_W("OTA update started..."); });
    ArduinoOTA.onEnd([]() { LOG_I("OTA complete, rebooting..."); });
    ArduinoOTA.onError([](ota_error_t error) { LOG_E("OTA failed [%u]", error); });

    ArduinoOTA.begin();
}

void NetManager::cancelAutoOffTimer()
{
    _autoOffDeadlineMs = 0;
}

void NetManager::scheduleAutoOff(uint32_t delaySec)
{
    if (!_lampState || !_lampState->isLampOn)
    {
        _autoOffDeadlineMs = 0;
        return;
    }

    if (delaySec == 0)
    {
        _autoOffDeadlineMs = 0;
        _lampState->isLampOn = false;
        LOG_I("Radar -> Away, immediate OFF");
    }
    else
    {
        _autoOffDeadlineMs = millis() + (delaySec * 1000UL);
        LOG_I("Radar -> Away, OFF in %us", delaySec);
    }
}

uint32_t NetManager::getAutoOffRemainingSec() const
{
    if (_autoOffDeadlineMs == 0 || !_lampState || !_lampState->isLampOn) return 0;
    long rem = (long)(_autoOffDeadlineMs - millis());
    return (rem > 0) ? (uint32_t)((rem + 999L) / 1000L) : 0;
}

void NetManager::loop()
{
    ArduinoOTA.handle();

    // Log once after initial NTP clock synchronization succeeds
    if (_ntpStarted && !_ntpLoggedOnce && isTimeSynced())
    {
        _ntpLoggedOnce = true;
        LOG_I("NTP synced: %s", getFormattedTime().c_str());
    }

    // Evaluate delayed auto-off deadline triggered by Climate Station radar
    if (_autoOffDeadlineMs > 0)
    {
        if (!_lampState->isLampOn)
        {
            _autoOffDeadlineMs = 0;
        }
        else if ((long)(millis() - _autoOffDeadlineMs) >= 0)
        {
            _autoOffDeadlineMs = 0;
            _lampState->isLampOn = false;
            LOG_I("Radar -> Auto-off timer expired");
        }
    }

    // Non-blocking Wi-Fi reconnect watchdog in STA mode
    if (!_apMode && (millis() - lastWifiCheckMs >= WIFI_WATCHDOG_INTERVAL_MS))
    {
        lastWifiCheckMs = millis();
        bool connected = (WiFi.status() == WL_CONNECTED);

        if (!connected)
        {
            if (_wasConnected)
            {
                _wasConnected = false;
                LOG_W("Wi-Fi link lost, reconnecting...");
            }
            WiFi.reconnect();
        }
        else if (!_wasConnected)
        {
            _wasConnected = true;
            startMdnsService();
            if (!_ntpStarted) startNtpSync();
            LOG_I("Wi-Fi restored: %s (%s.local)", WiFi.localIP().toString().c_str(), _hostname.c_str());
        }
    }
}

bool NetManager::isConnected() const
{
    return !_apMode && (WiFi.status() == WL_CONNECTED);
}
