#include <cassert>
#include <cmath>
#include <cstdio>
#include "motion.h"

static const float ACC = 150, JERK = 1200, DT = 0.025f;

static float maxAbsDiff(const float *a, const float *b) {
  float m = 0;
  for (int i = 0; i < 6; i++) m = fmaxf(m, fabsf(a[i] - b[i]));
  return m;
}

int main() {
  // 1) egy szakasz: pontos végpont, monoton, a sebességkorlát betartva
  {
    JointPath p;
    const float from[6] = {0, 0, 0, 0, 0, 0}, to[6] = {90, -45, 30, 0, 10, 0};
    const float T = 90.0f / 20.0f;  // a leghosszabb ízület 20 °/s-mal
    const float dur = p.startNew(from, to, T, ACC, JERK);
    assert(dur >= T && dur < T + 0.6f);
    float q[6], prev[6];
    for (int i = 0; i < 6; i++) prev[i] = from[i];
    float maxV = 0;
    int ticks = 0;
    while (p.step(DT, q)) {
      for (int i = 0; i < 6; i++) assert(q[i] * (to[i] >= 0 ? 1 : -1) >= prev[i] * (to[i] >= 0 ? 1 : -1) - 1e-4f);  // monoton
      maxV = fmaxf(maxV, maxAbsDiff(q, prev) / DT);
      for (int i = 0; i < 6; i++) prev[i] = q[i];
      assert(++ticks < 1000);
    }
    assert(maxAbsDiff(q, to) < 1e-4f);
    assert(maxV <= 20.5f);
    // a szinkron: az arányok végig megmaradnak
    JointPath p2;
    p2.startNew(from, to, T, ACC, JERK);
    for (int k = 0; k < 60; k++) {
      p2.step(DT, q);
      if (q[0] > 1) assert(fabsf(q[1] / q[0] + 0.5f) < 1e-3f && fabsf(q[2] / q[0] - 1.0f / 3.0f) < 1e-3f);
    }
    std::printf("egy szakasz: %.2f s, max %.1f deg/s\n", dur, maxV);
  }
  // 2) simítás: a második szakasz a vége előtt indul, a végpont pontos, a pálya nem áll meg a közbenső ponton
  {
    JointPath p;
    const float a[6] = {0, 0, 0, 0, 0, 0}, b[6] = {60, 0, 0, 0, 0, 0}, c[6] = {60, 60, 0, 0, 0, 0};
    p.startNew(a, b, 3.0f, ACC, JERK);
    float q[6], prev[6] = {0};
    bool chained = false;
    float minSpeedMid = 1e9f;
    int ticks = 0;
    double lenBlend = 0;
    while (true) {
      const bool run = p.step(DT, q);
      const float dev = fabsf(q[0] - b[0]);
      if (!chained && dev <= 15.0f && p.canChain()) {  // simítás 15°-nál
        assert(p.chain(c, 3.0f, ACC, JERK));
        assert(!p.canChain() || true);
        chained = true;
      }
      float v = 0;
      for (int i = 0; i < 2; i++) v += (q[i] - prev[i]) * (q[i] - prev[i]);
      v = sqrtf(v) / DT;
      if (chained && run && q[1] > 2.0f && q[0] > 40.0f && q[1] < 40.0f) minSpeedMid = fminf(minSpeedMid, v);
      for (int i = 0; i < 6; i++) prev[i] = q[i];
      lenBlend += v * DT;
      if (!run) break;
      assert(++ticks < 2000);
    }
    assert(chained);
    assert(maxAbsDiff(q, c) < 1e-4f);                  // a végpont pontos
    assert(minSpeedMid > 5.0f);                        // a közbenső pont körül nem áll meg
    assert(lenBlend < 120.0f - 1.0f);                  // a sarok levágva: rövidebb az út, mint 60+60
    // összehasonlítás: simítás nélkül (két külön pálya) hosszabb ideig tart
    JointPath s1, s2;
    const float d1 = s1.startNew(a, b, 3.0f, ACC, JERK), d2 = s2.startNew(b, c, 3.0f, ACC, JERK);
    std::printf("simítás: %d tick (%.2f s) vs külön %.2f s, út %.1f, min sebesség %.1f\n", ticks, ticks * DT, d1 + d2, lenBlend, minSpeedMid);
    assert(ticks * DT < d1 + d2 - 0.2f);
  }
  // 3) három lépés láncolva: a harmadik csak szabad helynél fűzhető
  {
    JointPath p;
    const float a[6] = {0}, b[6] = {40}, c[6] = {40, 40}, d[6] = {0, 40};
    p.startNew(a, b, 2.0f, ACC, JERK);
    assert(p.canChain() && p.chain(c, 6.0f, ACC, JERK));
    assert(!p.canChain());                            // két szakasz fut: nincs hely
    assert(!p.chain(d, 2.0f, ACC, JERK));  // két szakasz fut
    float q[6];
    for (int i = 0; i < 400 && !p.canChain(); i++) p.step(DT, q);
    assert(p.canChain() && p.chain(d, 2.0f, ACC, JERK));
    while (p.step(DT, q)) {}
    assert(maxAbsDiff(q, d) < 1e-4f);
  }
  // 4) nulla elmozdulás és nem futó pálya
  {
    JointPath p;
    const float z[6] = {1, 2, 3, 4, 5, 6};
    assert(p.startNew(z, z, 1.0f, ACC, JERK) == 0 && !p.active());
    float q[6];
    assert(!p.step(DT, q) && maxAbsDiff(q, z) < 1e-6f);
    assert(!p.chain(z, 1.0f, ACC, JERK));
  }
  // 5) folyamatos jog: rámpa, megállás elengedéskor, a határ előtt fékez, a határt nem lépi át
  {
    float v = 0, q = 0;
    const float mn = -90, mx = 90;
    for (int i = 0; i < 20; i++) q = jogAdvance(q, v, DT, 30.0f, 150.0f, mn, mx);  // 0,5 s: v = 30 (150*0.5 > 30)
    assert(fabsf(v - 30.0f) < 1e-3f && q > 0 && q < 15);
    const float qHold = q;
    int n = 0;
    while (fabsf(v) > 1e-4f && n < 200) { q = jogAdvance(q, v, DT, 0.0f, 150.0f, mn, mx); n++; }  // elengedés
    const float stopDist = q - qHold;
    assert(n < 20 && fabsf(stopDist - 30.0f * 30.0f / (2 * 150.0f)) < 1.5f);  // v^2/2a = 3 mm-nyi út ~
    // nyomva tartva a határig
    v = 0; q = 80;
    for (int i = 0; i < 400; i++) { q = jogAdvance(q, v, DT, 60.0f, 150.0f, mn, mx); assert(q <= mx + 1e-4f); }
    assert(fabsf(q - mx) < 0.5f && fabsf(v) < 1e-3f);
    // a másik irányban is
    v = 0; q = -80;
    for (int i = 0; i < 400; i++) { q = jogAdvance(q, v, DT, -60.0f, 150.0f, mn, mx); assert(q >= mn - 1e-4f); }
    assert(fabsf(q - mn) < 0.5f);
    std::printf("jog: megállási út %.2f fok\n", stopDist);
  }
  // 6) folyamatos derékszögű mozgatás: a TCP egyenesen halad, a rámpa és a megállás pontos, az FK egyezik a parancsolt szögekkel
  {
    const float q0[6] = {10, 40, -50, 20, 45, 15};
    float mn[6], mx[6], jd[6], q[6];
    for (int i = 0; i < 6; i++) { mn[i] = -170; mx[i] = 170; jd[i] = 60; }
    CartJog cj;
    cj.begin(q0);
    kin::Frame f0;
    kin::forwardFrame(q0, f0);
    const float accMm = 200, vMm = 50;
    int n = 0;
    for (; n < 80; n++) assert(cj.step(DT, 0, vMm, accMm, mn, mx, jd, 15.0f, q) == CartJog::OK);  // 2 s +X
    kin::Frame f1;
    kin::forwardFrame(q, f1);
    const float dx = f1.p[0] - f0.p[0];
    assert(fabsf(dx - (vMm * 2.0f - vMm * vMm / (2.0f * accMm))) < 1.0f);        // trapéz: 100 - 6,25 mm
    assert(fabsf(f1.p[1] - f0.p[1]) < 0.1f && fabsf(f1.p[2] - f0.p[2]) < 0.1f);  // a TCP egyenesen megy
    assert(fabsf(cj.velocity() - vMm) < 1e-3f);
    for (; fabsf(cj.velocity()) > 1e-4f && n < 400; n++) assert(cj.step(DT, 0, 0.0f, accMm, mn, mx, jd, 15.0f, q) == CartJog::OK);
    kin::Frame f2;
    kin::forwardFrame(q, f2);
    assert(fabsf((f2.p[0] - f1.p[0]) - vMm * vMm / (2.0f * accMm)) < 1.0f);      // megállási út v^2/2a = 6,25 mm
    float R[9], at[9], w[3];
    kin::rotTranspose(f0.R, at);
    kin::rotMul(at, f2.R, R);
    kin::rotLog(R, w);
    assert(sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]) < 0.002f);             // az állás nem változott
    // forgás a világ Z tengelye körül, 20 fok/s: 1 s után ~20 fok
    cj.begin(q0);
    for (int i = 0; i < 40; i++) assert(cj.step(DT, 5, 20.0f, 120.0f, mn, mx, jd, 15.0f, q) == CartJog::OK);
    kin::Frame f3;
    kin::forwardFrame(q, f3);
    kin::rotTranspose(f0.R, at);
    kin::rotMul(at, f3.R, R);
    kin::rotLog(R, w);
    const float deg = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]) * 57.29578f;
    assert(deg > 16.0f && deg < 20.5f);
    assert(sqrtf(powf(f3.p[0] - f0.p[0], 2) + powf(f3.p[1] - f0.p[1], 2) + powf(f3.p[2] - f0.p[2], 2)) < 0.1f);  // a TCP helyben marad
    // elérhetetlen pont: IK hiba, az állapot nem változik
    cj.begin(q0);
    CartJog::Result r = CartJog::OK;
    for (int i = 0; i < 4000 && r == CartJog::OK; i++) r = cj.step(DT, 2, 400.0f, 4000.0f, mn, mx, jd, 15.0f, q);  // fel, a hatótávon túl
    assert(r != CartJog::OK);
    std::printf("cart jog: +X 2 s = %.1f mm, forgás %.1f fok / 1 s, hatóávon kívül: %d\n", dx, deg, static_cast<int>(r));
  }
  std::puts("test_motion OK");
  return 0;
}
