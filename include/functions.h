#pragma once

#include<ESPAsyncWebServer.h>
#include<SPIFFS.h>


void startAP();
void initSPIFFS();
void setupServer();

extern AsyncWebServer server;