#include <cassert>
#include <cstdio>
#include <vector>
#include "axis.h"

// Hamis motor: a küldött kérésekre a valódi motor válaszformátumát adja.
class FakeMotor : public CanTransport {
 public:
  std::vector<mks::Frame> sent;
  std::vector<mks::Frame> queue;
  int64_t counts = 0;
  bool silent = false;
  uint32_t t = 0;

  bool send(const mks::Frame &f) override {
    sent.push_back(f);
    if (silent) return true;
    uint8_t one = 1;
    switch (f.data[0]) {
      case mks::QUERY_STATUS: queue.push_back(mks::makeFrame(f.id, mks::QUERY_STATUS, &one, 1)); break;
      case mks::SET_ENABLE: case mks::SET_ZERO: case mks::MOVE_ABS: case mks::EMERGENCY_STOP:
        queue.push_back(mks::makeFrame(f.id, static_cast<mks::Code>(f.data[0]), &one, 1)); break;
      case mks::READ_ENABLE: queue.push_back(mks::makeFrame(f.id, mks::READ_ENABLE, &one, 1)); break;
      case mks::READ_ENCODER: {
        uint8_t p[6];
        for (int i = 0; i < 6; i++) p[i] = (counts >> (8 * (5 - i))) & 0xFF;
        queue.push_back(mks::makeFrame(f.id, mks::READ_ENCODER, p, 6));
        break;
      }
    }
    return true;
  }
  bool receive(mks::Frame &f, uint32_t timeoutMs) override {
    if (queue.empty()) { t += timeoutMs; return false; }
    f = queue.front();
    queue.erase(queue.begin());
    return true;
  }
  void flush() override { queue.clear(); }
  uint32_t nowMs() override { return t; }
};

int main() {
  FakeMotor m;
  AxisConfig cfg = {1, 1.0f, false, -90.0f, 90.0f, 100, 80};
  Axis ax(m, cfg);

  uint8_t st = 0;
  assert(ax.readStatus(st) == AxisResult::OK && st == 1);
  assert(ax.setEnable(true) == AxisResult::OK);
  assert(ax.setZero() == AxisResult::OK);

  // 90 fok = 4096 = 0x1000 impulzus; sebesség 100 = 0x64, acc 80 = 0x50
  m.sent.clear();
  assert(ax.moveToDeg(90.0f, 100, st) == AxisResult::OK && st == 1);
  const mks::Frame &mv = m.sent.back();
  assert(mv.len == 8 && mv.data[0] == 0xF5 && mv.data[1] == 0x00 && mv.data[2] == 0x64 &&
         mv.data[3] == 0x50 && mv.data[4] == 0x00 && mv.data[5] == 0x10 && mv.data[6] == 0x00 &&
         mv.data[7] == 0xBA);

  // határon kívül: semmi nem megy ki a buszra
  m.sent.clear();
  assert(ax.moveToDeg(91.0f, 50, st) == AxisResult::OUT_OF_RANGE);
  assert(ax.moveToDeg(0.0f, 0, st) == AxisResult::OUT_OF_RANGE);
  assert(m.sent.empty());

  // sebességkorlát: 500 RPM kérés -> 100 RPM megy ki
  assert(ax.moveToDeg(10.0f, 500, st) == AxisResult::OK);
  assert(m.sent.back().data[1] == 0x00 && m.sent.back().data[2] == 0x64);

  // szögolvasás, áttétellel és megfordítással
  m.counts = 16384;
  float deg = 0;
  assert(ax.readAngleDeg(deg) == AxisResult::OK && deg > 359.99f && deg < 360.01f);
  AxisConfig cfg2 = {2, 10.0f, true, -90.0f, 90.0f, 100, 80};
  Axis ax2(m, cfg2);
  assert(ax2.readAngleDeg(deg) == AxisResult::OK && deg < -35.99f && deg > -36.01f);  // 360 fok / 10 áttétel, fordított

  // nincs válasz -> időtúllépés
  m.silent = true;
  assert(ax.readStatus(st) == AxisResult::TIMEOUT);
  assert(ax.moveToDeg(10.0f, 50, st) == AxisResult::TIMEOUT);
  std::puts("OK");
}
