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

// Lineáris (derékszögű) mozgás
constexpr float LIN_DEFAULT_MMS = 50.0f;    // alap TCP-sebesség (mm/s)
constexpr float LIN_DEG_PER_MM = 0.6f;      // forgási sebesség = TCP-sebesség * ennyi (fok/s per mm/s)
constexpr float LIN_ACCEL = 200.0f;         // TCP-gyorsulás (mm/s^2)
constexpr float LIN_JERK = 1600.0f;         // TCP-jerk S-görbe módban (mm/s^3)
constexpr float JOINT_ACC = 150.0f;         // ízületi gyorsulás S-görbe módban (fok/s^2, a legnagyobb úton lévő ízületre)
constexpr float JOINT_JERK = 1200.0f;       // ízületi jerk S-görbe módban (fok/s^3)
constexpr uint32_t LIN_TICK_MS = 25;        // a pálya mintavételezése (40 Hz)
constexpr float LIN_MAX_JOINT_DPS = 60.0f;  // az ízületi sebesség felső korlátja lineáris mozgásnál (fok/s)
constexpr float LIN_MAX_JUMP_DEG = 15.0f;   // ennél nagyobb ízületi ugrás két mintavétel között = szingularitás, megáll
