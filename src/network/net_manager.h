#pragma once
#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>

struct LampState {
    bool isLampOn;
    uint8_t colorMode;
    float brightness;
    int32_t touchDelta;
};

class NetManager {
public:
    void begin(LampState* statePtr);
    void loop();
    bool isConnected() const;

    // NTP Time helpers
    bool isTimeSynced() const;
    String getFormattedTime() const; // Повертає "HH:MM:SS" або "--:--:--"

    // Доступ для підмодулів web_api та link_api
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