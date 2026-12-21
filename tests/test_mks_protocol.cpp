#include <cassert>
#include <cstdio>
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

  std::puts("OK");
}
