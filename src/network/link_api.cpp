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

        if (req->method() == HTTP_POST && req->hasParam("presence", false)) {
            bool present = (req->getParam("presence", false)->value() == "1");

            if (present) {
                net.cancelAutoOffTimer();
                if (!st->isLampOn) {
                    st->isLampOn = true;
                    LOG_I("Radar -> Presence ON (M%u, %d%%)",
                          st->colorMode,
                          (int)roundf(st->brightness * 100.0f));
                }
            } else {
                uint32_t delaySec = 10;
                if (req->hasParam("delay", false)) {
                    delaySec = constrain((uint32_t)req->getParam("delay", false)->value().toInt(), 0U, 3600U);
                }
                net.scheduleAutoOff(delaySec);
            }
        }

        char resp[96];
        snprintf(resp, sizeof(resp), "{\"on\":%s,\"mode\":%u,\"bri\":%d,\"off_in\":%u}",
                 st->isLampOn ? "true" : "false",
                 st->colorMode,
                 (int)roundf(st->brightness * 100.0f),
                 net.getAutoOffRemainingSec());
        req->send(200, "application/json", resp);
    });
}