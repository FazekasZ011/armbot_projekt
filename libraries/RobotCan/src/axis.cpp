#include "axis.h"
#include <math.h>

using namespace mks;

const char *toString(AxisResult r) {
  switch (r) {
    case AxisResult::OK: return "ok";
    case AxisResult::TIMEOUT: return "nincs valasz";
    case AxisResult::BAD_REPLY: return "ertelmezhetetlen valasz";
    case AxisResult::MOTOR_FAIL: return "a motor elutasitotta";
    case AxisResult::OUT_OF_RANGE: return "hataron kivul / ervenytelen adat";
  }
  return "?";
}

bool Axis::request(const Frame &req, Frame &reply) {
  if (req.len == 0) return false;
  bus_.flush();
  if (!bus_.send(req)) return false;
  const uint32_t start = bus_.nowMs();
  while (bus_.nowMs() - start < timeoutMs_) {
    Frame f;
    if (!bus_.receive(f, 5)) continue;
    if (f.id != req.id || f.len < 2 || f.data[0] != req.data[0]) continue;
    if (!isValid(f)) continue;  // hibás CRC: eldobjuk
    reply = f;
    return true;
  }
  return false;
}

AxisResult Axis::queryByte(Code code, const uint8_t *payload, size_t n, uint8_t &value) {
  Frame reply;
  if (!request(makeFrame(cfg_.id, code, payload, n), reply)) return AxisResult::TIMEOUT;
  return parseByte(reply, code, value) ? AxisResult::OK : AxisResult::BAD_REPLY;
}

AxisResult Axis::readStatus(uint8_t &status) { return queryByte(QUERY_STATUS, nullptr, 0, status); }

AxisResult Axis::readEnabled(bool &enabled) {
  uint8_t v = 0;
  AxisResult r = queryByte(READ_ENABLE, nullptr, 0, v);
  if (r == AxisResult::OK) enabled = (v == 1);
  return r;
}

AxisResult Axis::readAngleDeg(float &deg, int64_t *counts) {
  Frame reply;
  int64_t c = 0;
  if (!request(makeFrame(cfg_.id, READ_ENCODER), reply)) return AxisResult::TIMEOUT;
  if (!parseEncoder(reply, c)) return AxisResult::BAD_REPLY;
  if (counts) *counts = c;
  deg = static_cast<float>(c) / countsPerDeg() * (cfg_.invert ? -1.0f : 1.0f);
  return AxisResult::OK;
}

AxisResult Axis::setEnable(bool on) {
  const uint8_t p = on ? 1 : 0;
  uint8_t v = 0;
  AxisResult r = queryByte(SET_ENABLE, &p, 1, v);
  if (r != AxisResult::OK) return r;
  return v == 1 ? AxisResult::OK : AxisResult::MOTOR_FAIL;
}

AxisResult Axis::setZero() {
  uint8_t v = 0;
  AxisResult r = queryByte(SET_ZERO, nullptr, 0, v);
  if (r != AxisResult::OK) return r;
  return v == 1 ? AxisResult::OK : AxisResult::MOTOR_FAIL;
}

AxisResult Axis::moveToDeg(float deg, uint16_t motorRpm, uint8_t &status) {
  if (!(deg >= cfg_.minDeg && deg <= cfg_.maxDeg)) return AxisResult::OUT_OF_RANGE;  // NaN is ide esik
  if (motorRpm == 0) return AxisResult::OUT_OF_RANGE;  // a 0 sebesség leállítást jelentene
  if (motorRpm > cfg_.maxRpm) motorRpm = cfg_.maxRpm;

  const long counts = lroundf(deg * countsPerDeg()) * (cfg_.invert ? -1 : 1);
  const Frame req = makeMoveAbs(cfg_.id, motorRpm, cfg_.acc, static_cast<int32_t>(counts));
  if (req.len == 0) return AxisResult::OUT_OF_RANGE;

  Frame reply;
  if (!request(req, reply)) return AxisResult::TIMEOUT;
  if (!parseByte(reply, MOVE_ABS, status)) return AxisResult::BAD_REPLY;
  return status == 0 ? AxisResult::MOTOR_FAIL : AxisResult::OK;
}

AxisResult Axis::stop() {
  Frame reply;
  uint8_t st = 0;
  if (!request(makeMoveAbs(cfg_.id, 0, cfg_.acc, 0), reply)) return AxisResult::TIMEOUT;
  if (!parseByte(reply, MOVE_ABS, st)) return AxisResult::BAD_REPLY;
  return st == 0 ? AxisResult::MOTOR_FAIL : AxisResult::OK;
}

AxisResult Axis::emergencyStop() {
  uint8_t v = 0;
  AxisResult r = queryByte(EMERGENCY_STOP, nullptr, 0, v);
  if (r != AxisResult::OK) return r;
  return v != 0 ? AxisResult::OK : AxisResult::MOTOR_FAIL;
}
