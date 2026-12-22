#include <cassert>
#include <cstdio>
#include <initializer_list>
#include "mks_protocol.h"

int main() {
  mks::Frame f = mks::makeFrame(1, mks::QUERY_STATUS);
  assert(f.len == 2 && f.data[0] == 0xF1 && f.data[1] == 0xF2);

  const uint8_t on = 1;
  f = mks::makeFrame(1, mks::SET_ENABLE, &on, 1);
  assert(f.len == 3 && f.data[2] == 0xF5 && mks::isValid(f));

  uint8_t v = 0;
  assert(mks::parseByte(f, mks::SET_ENABLE, v) && v == 1);
  f.data[2]++;
  assert(!mks::parseByte(f, mks::SET_ENABLE, v));

  const uint8_t minusTurn[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xC0, 0x00};
  f = mks::makeFrame(1, mks::READ_ENCODER, minusTurn, 6);
  int64_t c = 0;
  assert(mks::parseEncoder(f, c) && c == -16384);

  // A gyártói kézikönyv példái (V1.0.9, 11.4)
  auto eq = [](const mks::Frame &fr, std::initializer_list<uint8_t> b) {
    if (fr.len != b.size()) return false;
    size_t i = 0;
    for (uint8_t x : b) if (fr.data[i++] != x) return false;
    return true;
  };
  assert(eq(mks::makeMoveAbs(1, 600, 2, 0x4000), {0xF5, 0x02, 0x58, 0x02, 0x00, 0x40, 0x00, 0x92}));
  assert(eq(mks::makeMoveAbs(1, 600, 2, -0x4000), {0xF5, 0x02, 0x58, 0x02, 0xFF, 0xC0, 0x00, 0x11}));
  assert(eq(mks::makeMoveAbs(1, 300, 2, 0x28000), {0xF5, 0x01, 0x2C, 0x02, 0x02, 0x80, 0x00, 0xA7}));
  assert(eq(mks::makeMoveAbs(1, 0, 2, 0), {0xF5, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0xF8}));
  assert(eq(mks::makeFrame(1, mks::SET_ZERO), {0x92, 0x93}));
  assert(mks::makeMoveAbs(1, 3001, 2, 0).len == 0);
  assert(mks::makeMoveAbs(1, 100, 2, 8388608).len == 0);

  std::puts("OK");
}
