#pragma once
#include <sdkconfig.h>
#include <stddef.h>
#include <stdint.h>

#if CONFIG_IDF_TARGET_ESP32C3
constexpr int PIN_CAN_TX = 4;   // ESP32-C3 SuperMini
constexpr int PIN_CAN_RX = 5;
#else
constexpr int PIN_CAN_TX = 16;  // ESP32 WROOM-32
constexpr int PIN_CAN_RX = 17;
#endif

constexpr size_t NUM_AXES = 6;
constexpr float DEFAULT_DPS = 20.0f;        // alapértelmezett ízületi sebesség (fok/s)
constexpr uint32_t WATCHDOG_MS = 700;       // WebSocket-ről ARM-olt mozgásnál: ennyi ideig nincs ping -> lassú stop
constexpr uint32_t STATUS_PERIOD_MS = 100;  // állapot lekérdezés és küldés
