#include "mks_protocol.h"

namespace mks {

uint8_t checksum(uint16_t id, const uint8_t *data, size_t len) {
  uint32_t sum = id;
  for (size_t i = 0; i < len; i++) sum += data[i];
  return static_cast<uint8_t>(sum & 0xFF);
}

Frame makeFrame(uint16_t id, Code code, const uint8_t *payload, size_t n) {
  Frame f{};
  f.id = id;
  if (n > 6 || (n > 0 && payload == nullptr)) return f;
  f.data[0] = code;
  for (size_t i = 0; i < n; i++) f.data[1 + i] = payload[i];
  f.data[1 + n] = checksum(id, f.data, 1 + n);
  f.len = static_cast<uint8_t>(n + 2);
  return f;
}

Frame makeMoveAbs(uint16_t id, uint16_t speedRpm, uint8_t acc, int32_t axis) {
  if (speedRpm > 3000 || axis < -8388607 || axis > 8388607) return Frame{};
  const uint32_t a = static_cast<uint32_t>(axis) & 0xFFFFFF;
  const uint8_t p[6] = {static_cast<uint8_t>(speedRpm >> 8), static_cast<uint8_t>(speedRpm & 0xFF), acc,
                        static_cast<uint8_t>(a >> 16), static_cast<uint8_t>((a >> 8) & 0xFF),
                        static_cast<uint8_t>(a & 0xFF)};
  return makeFrame(id, MOVE_ABS, p, 6);
}

bool isValid(const Frame &f) {
  if (f.len < 2 || f.len > 8) return false;
  return checksum(f.id, f.data, f.len - 1) == f.data[f.len - 1];
}

bool parseByte(const Frame &f, Code code, uint8_t &value) {
  if (!isValid(f) || f.len != 3 || f.data[0] != code) return false;
  value = f.data[1];
  return true;
}

bool parseEncoder(const Frame &f, int64_t &counts) {
  if (!isValid(f) || f.len != 8 || f.data[0] != READ_ENCODER) return false;
  uint64_t raw = 0;
  for (int i = 1; i <= 6; i++) raw = (raw << 8) | f.data[i];
  if (raw & (1ULL << 47)) raw |= 0xFFFF000000000000ULL;  // előjel-kiterjesztés
  counts = static_cast<int64_t>(raw);
  return true;
}

}  // namespace mks
