#pragma once
#include <sdkconfig.h>
#include <driver/gpio.h>
#include <stdint.h>

#if CONFIG_IDF_TARGET_ESP32C3
constexpr gpio_num_t PIN_CAN_TX = GPIO_NUM_4;   // ESP32-C3 SuperMini
constexpr gpio_num_t PIN_CAN_RX = GPIO_NUM_5;
#else
constexpr gpio_num_t PIN_CAN_TX = GPIO_NUM_16;  // ESP32 WROOM-32
constexpr gpio_num_t PIN_CAN_RX = GPIO_NUM_17;
#endif

constexpr uint8_t MOTOR_ID = 1;
constexpr uint32_t REPLY_TIMEOUT_MS = 100;