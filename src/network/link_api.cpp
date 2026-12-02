#include "link_api.h"
#include "../config/config.h"
#include "../system/sys_logger.h"

void registerLinkApiRoutes(AsyncWebServer& server, NetManager& net)
{
    server.on("/api/link", HTTP_ANY, [&net](AsyncWebServerRequest *req) {
        if (!req->hasHeader("X-Link-Key") || req->getHeader("X-Link-Key")->value() != LINK_API_KEY) {
            return req->send(401, "application/json", "{\"error\":\"unauthorized\"}");
        }

        LampState* st = net.getLampState();
        st->lastStationRxMs = millis();

        // 1. Ingest environmental telemetry & active scene label from Climate Station (always active)
        if (req->hasParam("lux", false)) {
            st->extLux = req->getParam("lux", false)->value().toFloat();
        }
        if (req->hasParam("temp", false)) {
            st->extTemp = req->getParam("temp", false)->value().toFloat();
        }
        if (req->hasParam("hum", false)) {
            st->extHum = req->getParam("hum", false)->value().toFloat();
        }
        if (req->hasParam("present", false)) {
            st->extPresent = (req->getParam("present", false)->value() == "1");
        }
        if (req->hasParam("scene", false)) {
            String sc = req->getParam("scene", false)->value();
            sc.trim();
            if (sc.length() > 0) {
                snprintf(st->activeScene, sizeof(st->activeScene), "%s", sc.c_str());
            }
        }

        // 2. Execute automation & scene commands only when Station Sync mode is enabled
        if (st->stationSync && req->method() == HTTP_POST) {
            // 2.0 Remote Manual Override unlock from Climate Station
            if (req->hasParam("unlock", false) && req->getParam("unlock", false)->value() == "1") {
                if (st->overrideActive) {
                    net.clearManualOverride();
                    LOG_I("Station -> Manual override lock cleared");
                }
            }

            // 2A. Presence trigger from HLK-LD2410 radar
            if (req->hasParam("presence", false)) {
                bool present = (req->getParam("presence", false)->value() == "1");
                st->extPresent = present;

                if (present) {
                    net.cancelAutoOffTimer();
                    if (!st->overrideActive && !st->isLampOn) {
                        st->isLampOn = true;
                        LOG_I("Station -> Presence ON (M%u, %d%%)",
                              st->colorMode,
                              (int)roundf(st->brightness * 100.0f));
                    }
                } else {
                    // User left the room: release manual override lock for the next occupancy cycle
                    if (st->overrideActive) {
                        net.clearManualOverride();
                    }
                    uint32_t delaySec = 10;
                    if (req->hasParam("delay", false)) {
                        delaySec = constrain((uint32_t)req->getParam("delay", false)->value().toInt(), 0U, 3600U);
                    }
                    net.scheduleAutoOff(delaySec);
                }
            }

            // 2B. Direct scene overrides from Climate Station (blocked while Manual Override lock is active)
            if (!st->overrideActive) {
                if (req->hasParam("scene_on", false)) {
                    st->isLampOn = (req->getParam("scene_on", false)->value() == "1");
                    net.cancelAutoOffTimer();
                }
                if (req->hasParam("scene_mode", false)) {
                    st->colorMode = constrain(req->getParam("scene_mode", false)->value().toInt(), 1, 3);
                }
                if (req->hasParam("scene_bri", false)) {
                    int briPct = constrain(req->getParam("scene_bri", false)->value().toInt(), 10, 100);
                    st->brightness = briPct / 100.0f;
                }
            }
        }

        // 3. Return current lamp state, sync mode, and override lock status to Climate Station
        char resp[128];
        snprintf(resp, sizeof(resp),
                 "{\"on\":%s,\"mode\":%u,\"bri\":%d,\"off_in\":%u,\"sync\":%s,\"ovr\":%s}",
                 st->isLampOn ? "true" : "false",
                 st->colorMode,
                 (int)roundf(st->brightness * 100.0f),
                 net.getAutoOffRemainingSec(),
                 st->stationSync ? "true" : "false",
                 st->overrideActive ? "true" : "false");
        req->send(200, "application/json", resp);
    });
}