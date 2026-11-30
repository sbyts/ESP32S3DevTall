#pragma once
#include <ESPAsyncWebServer.h>
#include "net_manager.h"

void registerLinkApiRoutes(AsyncWebServer& server, NetManager& net);