#pragma once
#include <stddef.h>
#include <stdint.h>

namespace mks {

enum Code : uint8_t {
  READ_ENCODER   = 0x31,
  READ_ENABLE    = 0x3A,
  QUERY_STATUS   = 0xF1,
  SET_ENABLE     = 0xF3,
  EMERGENCY_STOP = 0xF7,
};

struct Frame {
  uint16_t id;
  uint8_t len;
  uint8_t data[8];
};

uint8_t checksum(uint16_t id, const uint8_t *data, size_t len);

// Keret: kód + legfeljebb 6 adatbájt + CRC. Túl hosszú adatnál len = 0.
Frame makeFrame(uint16_t id, Code code, const uint8_t *payload = nullptr, size_t n = 0);

bool isValid(const Frame &f);

// false, ha a keret nem a várt kódú / hosszúságú, vagy hibás a CRC.
bool parseByte(const Frame &f, Code code, uint8_t &value);
bool parseEncoder(const Frame &f, int64_t &counts);

}  // namespace mks
