#if defined(ARDUINO_ARCH_ESP32)
#include "twai_bus.h"
#include <Arduino.h>
#include <driver/twai.h>
#include <string.h>

bool TwaiBus::begin(int txPin, int rxPin) {
  twai_general_config_t g =
      TWAI_GENERAL_CONFIG_DEFAULT(static_cast<gpio_num_t>(txPin), static_cast<gpio_num_t>(rxPin), TWAI_MODE_NORMAL);
  g.tx_queue_len = 16;
  g.rx_queue_len = 32;
  twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  return twai_driver_install(&g, &t, &f) == ESP_OK && twai_start() == ESP_OK;
}

bool TwaiBus::ready() {
  twai_status_info_t s;
  if (twai_get_status_info(&s) != ESP_OK) return false;
  if (s.state == TWAI_STATE_RUNNING) return true;
  if (s.state == TWAI_STATE_BUS_OFF) twai_initiate_recovery();
  else if (s.state == TWAI_STATE_STOPPED) twai_start();
  return false;
}

bool TwaiBus::send(const mks::Frame &f) {
  if (f.len == 0 || !ready()) return false;
  twai_message_t m = {};
  m.identifier = f.id;
  m.data_length_code = f.len;
  memcpy(m.data, f.data, f.len);
  return twai_transmit(&m, pdMS_TO_TICKS(20)) == ESP_OK;
}

bool TwaiBus::receive(mks::Frame &f, uint32_t timeoutMs) {
  twai_message_t m;
  if (twai_receive(&m, pdMS_TO_TICKS(timeoutMs)) != ESP_OK) return false;
  if (m.extd || m.rtr || m.data_length_code > 8) return false;
  f = mks::Frame{};
  f.id = static_cast<uint16_t>(m.identifier);
  f.len = m.data_length_code;
  memcpy(f.data, m.data, f.len);
  return true;
}

void TwaiBus::flush() {
  twai_message_t m;
  while (twai_receive(&m, 0) == ESP_OK) {}
}

uint32_t TwaiBus::nowMs() { return millis(); }

bool TwaiBus::counters(int &state, uint32_t &txErr, uint32_t &rxErr, uint32_t &busErr) {
  twai_status_info_t s;
  if (twai_get_status_info(&s) != ESP_OK) return false;
  state = static_cast<int>(s.state);
  txErr = s.tx_error_counter;
  rxErr = s.rx_error_counter;
  busErr = s.bus_error_count;
  return true;
}
#endif
