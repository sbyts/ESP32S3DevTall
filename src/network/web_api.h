#pragma once
#include <ESPAsyncWebServer.h>
#include "net_manager.h"

void registerWebApiRoutes(AsyncWebServer& server, NetManager& net);