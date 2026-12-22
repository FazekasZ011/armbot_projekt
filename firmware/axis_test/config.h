#pragma once
#include <sdkconfig.h>
#include <stdint.h>
#include <axis.h>

#if CONFIG_IDF_TARGET_ESP32C3
constexpr int PIN_CAN_TX = 4;   // ESP32-C3 SuperMini
constexpr int PIN_CAN_RX = 5;
#else
constexpr int PIN_CAN_TX = 16;  // ESP32 WROOM-32
constexpr int PIN_CAN_RX = 17;
#endif

constexpr size_t NUM_AXES = 5;

// id, gearRatio, invert, minDeg, maxDeg, maxRpm, acc
// FIGYELEM: a gearRatio és a határok a valós mechanikához igazítandók, mielőtt a kar összeáll!
const AxisConfig AXES[NUM_AXES] = {
    {1, 1.0f, false, -90.0f, 90.0f, 100, 80},
    {2, 1.0f, false, -90.0f, 90.0f, 100, 80},
    {3, 1.0f, false, -90.0f, 90.0f, 100, 80},
    {4, 1.0f, false, -90.0f, 90.0f, 100, 80},
    {5, 1.0f, false, -90.0f, 90.0f, 100, 80},
};
