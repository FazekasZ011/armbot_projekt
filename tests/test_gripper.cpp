#include <assert.h>
#include <stdio.h>
#include "gripper_ctl.h"
#include "gripper_protocol.h"

using namespace grip;

static void protocol() {
  mks::Frame f = makeMove(40, 60, 500);
  assert(f.len == 6 && f.id == ID && mks::isValid(f));
  Request r;
  assert(parseRequest(f, r) && r.code == MOVE && r.pos == 40 && r.speed == 60 && r.limitMa == 500);
  assert(makeMove(101, 0, 0).len == 0);
  f = makeSetup(1950, 1050);
  assert(parseRequest(f, r) && r.code == SETUP && r.usOpen == 1950 && r.usClose == 1050);
  assert(makeSetup(300, 1000).len == 0 && makeSetup(1000, 2600).len == 0);
  assert(parseRequest(makeStatusReq(), r) && r.code == STATUS);
  assert(parseRequest(makeRelease(), r) && r.code == RELEASE);
  assert(parseRequest(makeStop(), r) && r.code == STOP);
  assert(parseRequest(makeStop(0), r) && r.code == STOP);  // broadcast vészstop
  mks::Frame bad = makeMove(10, 0, 0);
  bad.data[1] ^= 1;  // hibás CRC
  assert(!parseRequest(bad, r));
  mks::Frame other = makeMove(10, 0, 0);
  other.id = 3;
  other.data[other.len - 1] = mks::checksum(3, other.data, other.len - 1);
  assert(!parseRequest(other, r));  // nem a gripperé
  mks::Frame b0 = makeStatusReq(); b0.id = 0; b0.data[b0.len - 1] = mks::checksum(0, b0.data, b0.len - 1);
  assert(!parseRequest(b0, r));  // broadcastban csak a vészstop érvényes
  Status s;
  s.pos = 33; s.target = 0; s.mA = 1234; s.flags = F_MOVING | F_OBJECT;
  Status t;
  assert(parseStatus(makeStatusReply(s), t));
  assert(t.pos == 33 && t.target == 0 && t.mA == 1234 && t.moving() && t.object() && !t.fault());
  mks::Frame sf = makeStatusReply(s);
  sf.data[1] = 101;
  sf.data[sf.len - 1] = mks::checksum(sf.id, sf.data, sf.len - 1);
  assert(!parseStatus(sf, t));
  puts("protokoll OK");
}

static void run(GripperCtl &c, uint32_t &now, uint32_t ms, uint16_t mA) {
  for (uint32_t i = 0; i < ms; i += 10) { now += 10; c.update(now, mA, true); }
}

static void motion() {
  GripperCtl c; c.begin(GripperParams{});
  uint32_t now = 1000;
  c.update(now, 20, true);
  assert(c.status().released() && c.servoUs() == 0);  // induláskor nincs impulzus
  c.move(0, 100, 0, now);
  assert(!c.status().released() && c.servoUs() == 1900);  // az indulás nyitott feltételezéssel
  run(c, now, 500, 80);
  assert(c.status().pos > 40 && c.status().pos < 60 && c.status().moving());
  run(c, now, 700, 80);
  assert(c.status().pos == 0 && !c.status().moving() && !c.status().object());
  assert(c.servoUs() == 1100);
  c.move(100, 50, 0, now);
  run(c, now, 3000, 80);
  assert(c.status().pos == 100 && c.servoUs() == 1900);
  puts("mozgas OK");
}

static void objectDetect() {
  GripperCtl c; c.begin(GripperParams{});
  uint32_t now = 1000;
  c.move(100, 0, 0, now); run(c, now, 100, 50);
  c.move(0, 50, 400, now);
  // az indítási áramlökés (200 ms) nem számít tárgynak
  run(c, now, 150, 700);
  assert(!c.status().object());
  run(c, now, 250, 100);  // közben elmúlt az áramlökés: normál áram
  assert(!c.status().object() && c.status().moving());
  float posBefore = c.status().pos;
  // tárgy: az áram a korlát fölé megy és ott marad
  run(c, now, 400, 600);
  assert(c.status().object() && !c.status().moving());
  const uint8_t held = c.status().pos;
  assert(held < posBefore && held > 0);
  run(c, now, 1000, 600);
  assert(c.status().pos == held && c.status().object());  // tartja, nem zár tovább
  // új parancs törli a jelzést
  c.move(100, 50, 0, now);
  assert(!c.status().object());
  run(c, now, 3000, 600);  // nyitás közben a magas áram nem tárgy-érzékelés
  assert(c.status().pos == 100 && !c.status().object() && !c.status().fault());
  // rövid áramcsúcs (< detectMs) nem tárgy
  c.move(0, 50, 400, now);
  run(c, now, 300, 100);
  run(c, now, 60, 800);
  run(c, now, 500, 100);
  assert(!c.status().object());
  puts("targyerzekeles OK");
}

static void faults() {
  GripperCtl c; c.begin(GripperParams{});
  uint32_t now = 1000;
  c.move(0, 50, 0, now);
  run(c, now, 100, 1200);
  assert(!c.status().fault());  // 300 ms alatt még nincs hiba
  run(c, now, 400, 1200);
  assert(c.status().fault() && c.status().released() && c.servoUs() == 0);
  c.move(50, 50, 0, now);  // új parancs: hiba törölve, a servo újra hajtva
  assert(!c.status().fault() && c.servoUs() != 0);
  // szenzor nélkül nincs tárgy- és túláram-védelem, de a jelzés megvan
  GripperCtl d; d.begin(GripperParams{});
  uint32_t n2 = 1000;
  d.move(0, 50, 0, n2);
  for (int i = 0; i < 100; i++) { n2 += 10; d.update(n2, 5000, false); }
  assert(!d.status().object() && !d.status().fault() && (d.status().flags & F_NOSENSOR));
  // stop és release
  GripperCtl e; e.begin(GripperParams{});
  uint32_t n3 = 1000;
  e.move(0, 50, 0, n3);
  run(e, n3, 500, 50);
  e.stop();
  const uint8_t p = e.status().pos;
  run(e, n3, 500, 50);
  assert(e.status().pos == p && !e.status().moving() && e.servoUs() != 0);
  e.release();
  assert(e.status().released() && e.servoUs() == 0);
  // SETUP: a végállások módosulnak
  e.setup(2000, 1000);
  e.move(100, 0, 0, n3);
  run(e, n3, 3000, 50);
  assert(e.servoUs() == 2000);
  puts("hibak OK");
}

int main() {
  protocol();
  motion();
  objectDetect();
  faults();
  puts("OK");
  return 0;
}
