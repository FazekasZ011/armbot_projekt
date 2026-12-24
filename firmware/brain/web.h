#pragma once
#include <stddef.h>

// WiFi (állomás vagy saját hotspot), HTTP + WebSocket (/ws) + OTA (/update).
void webBegin(const char *ssid, const char *pass);
void webTick();                                       // a loop() hívja
bool webPopCommand(char *out, size_t cap);            // WebSocketen érkezett parancs, ha van
void webBroadcast(const char *json);                  // minden WebSocket-kliensnek
size_t webClients();
bool webOtaActive();
const char *webMode();                                // "STA" vagy "AP"
const char *webIp();
const char *webSsid();
