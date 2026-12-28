#include "gripper_protocol.h"

namespace grip {

using mks::Frame;

static Frame make(uint16_t id, uint8_t code, const uint8_t *p, size_t n) {
  Frame f{};
  if (n > 6) return f;
  f.id = id;
  f.data[0] = code;
  for (size_t i = 0; i < n; i++) f.data[1 + i] = p[i];
  f.len = static_cast<uint8_t>(n + 2);
  f.data[n + 1] = mks::checksum(id, f.data, n + 1);
  return f;
}

Frame makeMove(uint8_t pos, uint8_t speed, uint16_t limitMa) {
  if (pos > 100) return Frame{};
  const uint8_t d[4] = {pos, speed, static_cast<uint8_t>(limitMa >> 8), static_cast<uint8_t>(limitMa & 0xFF)};
  return make(ID, MOVE, d, 4);
}

Frame makeStatusReq() { return make(ID, STATUS, nullptr, 0); }

Frame makeSetup(uint16_t usOpen, uint16_t usClose) {
  if (usOpen < 500 || usOpen > 2500 || usClose < 500 || usClose > 2500) return Frame{};
  const uint8_t d[4] = {static_cast<uint8_t>(usOpen >> 8), static_cast<uint8_t>(usOpen & 0xFF),
                        static_cast<uint8_t>(usClose >> 8), static_cast<uint8_t>(usClose & 0xFF)};
  return make(ID, SETUP, d, 4);
}

Frame makeRelease() { return make(ID, RELEASE, nullptr, 0); }
Frame makeStop(uint16_t id) { return make(id, STOP, nullptr, 0); }

Frame makeStatusReply(const Status &s) {
  const uint8_t d[5] = {s.pos, s.target, static_cast<uint8_t>(s.mA >> 8), static_cast<uint8_t>(s.mA & 0xFF), s.flags};
  return make(ID, STATUS, d, 5);
}

bool parseStatus(const Frame &f, Status &s) {
  if (f.id != ID || f.len != 7 || f.data[0] != STATUS || !mks::isValid(f)) return false;
  if (f.data[1] > 100 || f.data[2] > 100) return false;
  s.pos = f.data[1];
  s.target = f.data[2];
  s.mA = static_cast<uint16_t>((f.data[3] << 8) | f.data[4]);
  s.flags = f.data[5];
  return true;
}

bool parseRequest(const Frame &f, Request &r) {
  if ((f.id != ID && f.id != 0) || f.len < 2 || !mks::isValid(f)) return false;
  r = Request{};
  const uint8_t c = f.data[0];
  if (f.id == 0) {  // broadcast: csak vészstop
    if (c != STOP || f.len != 2) return false;
    r.code = STOP;
    return true;
  }
  switch (c) {
    case MOVE:
      if (f.len != 6 || f.data[1] > 100) return false;
      r.code = MOVE;
      r.pos = f.data[1];
      r.speed = f.data[2];
      r.limitMa = static_cast<uint16_t>((f.data[3] << 8) | f.data[4]);
      return true;
    case STATUS:
    case RELEASE:
    case STOP:
      if (f.len != 2) return false;
      r.code = static_cast<Code>(c);
      return true;
    case SETUP:
      if (f.len != 6) return false;
      r.code = SETUP;
      r.usOpen = static_cast<uint16_t>((f.data[1] << 8) | f.data[2]);
      r.usClose = static_cast<uint16_t>((f.data[3] << 8) | f.data[4]);
      return r.usOpen >= 500 && r.usOpen <= 2500 && r.usClose >= 500 && r.usClose <= 2500;
    default:
      return false;
  }
}

}  // namespace grip
