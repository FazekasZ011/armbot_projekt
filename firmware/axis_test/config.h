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

constexpr size_t NUM_AXES = 6;

// Armold (Sweep Dynamics): 26:1 cikloid hajtas minden izuleten (MK8 es ujabb; az MK7 20:1 volt).
// FIGYELEM: a hatarok es sebessegek ovatos INDULO becslesek, nem gyari adatok - a valos mechanikan ellenorizd!
// 0 fok = fuggoleges alaphelyzet (az indulaskori allas legyen ez, vagy nullazz: z).
// Motor 130 RPM = 30 fok/s, 200 RPM = kb. 46 fok/s az izuleten.
// id, gearRatio, invert, minDeg, maxDeg, maxRpm (motor), acc
const AxisConfig AXES[NUM_AXES] = {
    {1, 26.0f, false,  -90.0f,  90.0f, 130, 50},  // J1 bazis
    {2, 26.0f, false,  -60.0f,  60.0f, 130, 50},  // J2 vall
    {3, 26.0f, false,  -90.0f,  90.0f, 130, 50},  // J3 konyok
    {4, 26.0f, false,  -90.0f,  90.0f, 200, 50},  // J4 csuklo 1
    {5, 26.0f, false,  -80.0f,  80.0f, 200, 50},  // J5 csuklo 2
    {6, 26.0f, false, -150.0f, 150.0f, 200, 50},  // J6 csuklo 3
};
