#pragma once
#include <stdint.h>
#include "mks_protocol.h"

// Hardverfüggetlen CAN-csatoló: az ESP32-n a TwaiBus valósítja meg, a PC-s tesztben egy hamis motor.
class CanTransport {
 public:
  virtual ~CanTransport() {}
  virtual bool send(const mks::Frame &f) = 0;
  virtual bool receive(mks::Frame &f, uint32_t timeoutMs) = 0;
  virtual void flush() = 0;
  virtual uint32_t nowMs() = 0;
};
