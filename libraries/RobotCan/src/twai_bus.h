#pragma once
#include "can_transport.h"

// ESP32 TWAI (CAN) megvalósítás, 500 kbps. Csak ESP32-n fordul, máshol üres.
class TwaiBus : public CanTransport {
 public:
  bool begin(int txPin, int rxPin);
  bool send(const mks::Frame &f) override;
  bool receive(mks::Frame &f, uint32_t timeoutMs) override;
  void flush() override;
  uint32_t nowMs() override;

  bool ready();  // busz-off utáni helyreállítás is
  bool counters(int &state, uint32_t &txErr, uint32_t &rxErr, uint32_t &busErr);
};
