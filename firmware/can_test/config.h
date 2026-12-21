#pragma once
#include <driver/gpio.h>
#include <stdint.h>

constexpr gpio_num_t PIN_CAN_TX = GPIO_NUM_4;  // VP230 "TX" lába
constexpr gpio_num_t PIN_CAN_RX = GPIO_NUM_5;  // VP230 "RX" lába
constexpr uint8_t MOTOR_ID = 1;
constexpr uint32_t REPLY_TIMEOUT_MS = 100;
