#pragma once
#include <stdint.h>

// ESP32-C3 SuperMini. A bekötés a lábak szerint (a CAN-lábak megegyeznek a brain C3-as beállításával).
// Ha másképp kötötted, itt írd át. A GPIO2, GPIO8 és GPIO9 indításkor értelmezett láb, ezeket kerültük.
constexpr int PIN_CAN_TX = 4;   // VP230 TXD
constexpr int PIN_CAN_RX = 5;   // VP230 RXD
constexpr int PIN_SERVO = 3;    // MG90S jel (narancs/sárga vezeték)
constexpr int PIN_SDA = 6;      // INA219
constexpr int PIN_SCL = 7;

// INA219 a servo tápvezetékében (sorosan). A legtöbb modul 0,1 ohmos söntöt (R100) használ.
constexpr uint8_t INA_ADDR = 0x40;
constexpr uint32_t SHUNT_MOHM = 100;

constexpr uint32_t LOOP_MS = 10;  // vezérlési ütem (100 Hz)
