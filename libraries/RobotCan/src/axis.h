#pragma once
#include <stddef.h>
#include <stdint.h>
#include "can_transport.h"

enum class AxisResult : uint8_t { OK, TIMEOUT, BAD_REPLY, MOTOR_FAIL, OUT_OF_RANGE };
const char *toString(AxisResult r);

struct AxisConfig {
  uint8_t id;
  float gearRatio;   // motorfordulat / ízületi fordulat (1.0 = közvetlen)
  bool invert;       // ízületi irány megfordítása
  float minDeg;      // szoftveres határ az ízületen (a nullponthoz képest)
  float maxDeg;
  uint16_t maxRpm;   // motorfordulatszám-korlát
  uint8_t acc;       // gyorsulás 0..255 (nagyobb = gyorsabb)
};

class Axis {
 public:
  Axis(CanTransport &bus, const AxisConfig &cfg) : bus_(bus), cfg_(cfg) {}

  uint8_t id() const { return cfg_.id; }
  void setConfig(const AxisConfig &c) { cfg_ = c; }
  void setTimeoutMs(uint32_t t) { timeoutMs_ = t; }
  // Ízületi fok/s -> motor RPM az áttétellel (1 RPM motor = 6 fok/s motoron)
  float rpmForDegPerSec(float dps) const { return dps * cfg_.gearRatio / 6.0f; }
  const AxisConfig &config() const { return cfg_; }

  AxisResult readStatus(uint8_t &status);        // 1 = áll, 2/3 = gyorsul/lassul, 4 = teljes sebesség
  AxisResult readEnabled(bool &enabled);
  AxisResult readAngleDeg(float &deg, int64_t *counts = nullptr);
  AxisResult setEnable(bool on);
  AxisResult setZero();                          // a jelenlegi helyzet lesz a 0 (terheletlen / ismert helyzetben!)
  AxisResult moveToDeg(float deg, uint16_t motorRpm, uint8_t &status);
  AxisResult stop();                             // lassú leállás a beállított gyorsulással
  AxisResult emergencyStop();                    // azonnali leállás (0xF7)

 private:
  bool request(const mks::Frame &req, mks::Frame &reply);
  AxisResult queryByte(mks::Code code, const uint8_t *payload, size_t n, uint8_t &value);
  float countsPerDeg() const { return 16384.0f * cfg_.gearRatio / 360.0f; }

  CanTransport &bus_;
  AxisConfig cfg_;
  uint32_t timeoutMs_ = 100;
};
