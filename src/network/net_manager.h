#pragma once
#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>

struct LampState {
    // Core lighting & capacitive touch state
    bool isLampOn;
    uint8_t colorMode;
    float brightness;
    int32_t touchDelta;

    // Operating mode: true = Climate Station Sync, false = Local Standalone
    bool stationSync;

    // Manual Override protection: blocks station commands until user leaves room (presence=0)
    bool manualOverrideEnabled;
    bool overrideActive;

    // External environmental telemetry & active scene received from Climate Station (/api/link)
    float extLux;
    float extTemp;
    float extHum;
    bool extPresent;
    unsigned long lastStationRxMs;
    char activeScene[24];
};

class NetManager {
public:
    void begin(LampState* statePtr);
    void loop();
    bool isConnected() const;

    // NTP time synchronization helpers
    bool isTimeSynced() const;
    String getFormattedTime() const;

    // Climate Station synchronization & Manual Override controls (persisted in NVS)
    void setStationSync(bool enabled);
    void setManualOverrideEnabled(bool enabled);
    void triggerManualOverride();
    void clearManualOverride();
    bool isStationOnline() const;

    // Accessors for web_api and link_api submodules
    LampState* getLampState() const { return _lampState; }
    Preferences& getPrefs() { return _prefs; }
    bool isApMode() const { return _apMode; }
    const String& getConnectedSsid() const { return _connectedSsid; }
    const String& getAdminUser() const { return _adminUser; }
    const String& getAdminPass() const { return _adminPass; }
    const String& getHostname() const { return _hostname; }

    void cancelAutoOffTimer();
    void scheduleAutoOff(uint32_t delaySec);
    uint32_t getAutoOffRemainingSec() const;

private:
    LampState* _lampState = nullptr;
    AsyncWebServer _server{80};
    Preferences _prefs;

    bool _apMode = false;
    bool _wasConnected = false;
    bool _ntpStarted = false;
    bool _ntpLoggedOnce = false;
    String _connectedSsid = "None";
    String _adminUser = "admin";
    String _adminPass = "admin";
    String _hostname  = "ridy-lamp";
    unsigned long _autoOffDeadlineMs = 0;

    void connectMultiAP();
    void startFallbackAP();
    void startMdnsService();
    void startNtpSync();
    void setupOTA();
};

extern NetManager netManager;
