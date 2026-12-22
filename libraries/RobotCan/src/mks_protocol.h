#pragma once
#include <stddef.h>
#include <stdint.h>

namespace mks {

enum Code : uint8_t {
  READ_ENCODER   = 0x31,
  READ_ENABLE    = 0x3A,
  SET_ZERO       = 0x92,
  QUERY_STATUS   = 0xF1,
  SET_ENABLE     = 0xF3,
  MOVE_ABS       = 0xF5,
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

// Abszolút koordinátás mozgás (0xF5): speed 0..3000 RPM, acc 0..255,
// axis = int24 (16384 / motorfordulat). speed = 0 -> lassú leállítás acc-vel.
// Tartományon kívüli adatnál len = 0.
Frame makeMoveAbs(uint16_t id, uint16_t speedRpm, uint8_t acc, int32_t axis);

bool isValid(const Frame &f);

// false, ha a keret nem a várt kódú / hosszúságú, vagy hibás a CRC.
bool parseByte(const Frame &f, Code code, uint8_t &value);
bool parseEncoder(const Frame &f, int64_t &counts);

}  // namespace mks
