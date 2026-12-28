#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "kinematics.h"

static float rnd(float lo, float hi) { return lo + (hi - lo) * (float)rand() / (float)RAND_MAX; }

int main() {
  const float mn[6] = {-170, -90, -140, -170, -120, -170};
  const float mx[6] = {170, 90, 140, 170, 120, 170};

  // 1) a kinematika mért pózai: IK a pózhoz közeli tippről visszaadja a pózt
  const float poses[][6] = {{30, -20, 40, 10, -30, 50}, {-45, 30, -60, 70, 20, -40}, {45, 0, 0, 0, 0, 0},
                            {0, 45, 0, 0, 0, 0}, {0, 0, 45, 0, 0, 0}, {0, 0, 0, 45, 0, 0}};
  const float zero[6] = {0, 0, 0, 0, 0, 0};
  for (const auto &p : poses) {
    kin::Frame f;
    kin::forwardFrame(p, f);
    float q[6], em, ed, seed[6];
    for (int i = 0; i < 6; i++) seed[i] = p[i] + (i % 2 ? 7.0f : -7.0f);
    const bool ok = kin::inverse(f, seed, mn, mx, q, &em, &ed);
    kin::Frame g;
    kin::forwardFrame(q, g);
    const float dx = f.p[0] - g.p[0], dy = f.p[1] - g.p[1], dz = f.p[2] - g.p[2];
    assert(ok);
    assert(sqrtf(dx * dx + dy * dy + dz * dz) < 0.03f);
  }

  // 2) véletlen pózok, a határokon belül; a tipp a megoldás közelében (mint egy pályamenti követésnél)
  srand(12345);
  int good = 0, total = 400;
  float worstMm = 0, worstDeg = 0;
  for (int n = 0; n < total; n++) {
    float q0[6], qs[6], q[6], em, ed;
    for (int i = 0; i < 6; i++) {
      q0[i] = rnd(mn[i] * 0.7f, mx[i] * 0.7f);
      qs[i] = q0[i] + rnd(-8, 8);
    }
    kin::Frame f;
    kin::forwardFrame(q0, f);
    if (kin::inverse(f, qs, mn, mx, q, &em, &ed)) good++;
    if (em > worstMm) worstMm = em;
    if (ed > worstDeg) worstDeg = ed;
    for (int i = 0; i < 6; i++) assert(q[i] >= mn[i] - 1e-3f && q[i] <= mx[i] + 1e-3f);
  }
  std::printf("kozeli tipp: %d/%d sikeres, legrosszabb %.3f mm %.3f fok\n", good, total, worstMm, worstDeg);
  assert(good >= total * 99 / 100);

  // 3) távoli tipp (nullhelyzetből): ritkán lehet lokális minimum, de a többség jó
  int far = 0;
  for (int n = 0; n < total; n++) {
    float q0[6], q[6];
    for (int i = 0; i < 6; i++) q0[i] = rnd(mn[i] * 0.6f, mx[i] * 0.6f);
    kin::Frame f;
    kin::forwardFrame(q0, f);
    if (kin::inverse(f, zero, mn, mx, q)) far++;
  }
  std::printf("tavoli tipp: %d/%d sikeres\n", far, total);
  if (far < total * 6 / 10) { std::puts("tavoli tipp tul gyenge"); return 1; }

  // 4) elérhetetlen cél: nem sikeres, de a határokat betartja és nem lesz NaN
  kin::Pose far_{2000, 0, 0, 0, 0, 0};
  float q[6], em, ed;
  assert(!kin::inverse(far_, zero, mn, mx, q, &em, &ed));
  for (int i = 0; i < 6; i++) assert(std::isfinite(q[i]) && q[i] >= mn[i] - 1e-3f && q[i] <= mx[i] + 1e-3f);
  assert(em > 100);

  // 5) Euler <-> Frame oda-vissza
  kin::Pose p{100, 200, 300, 20, -35, 150};
  kin::Pose p2 = kin::frameToPose(kin::poseToFrame(p));
  assert(fabsf(p.x - p2.x) < 1e-4f && fabsf(p.rx - p2.rx) < 1e-3f && fabsf(p.ry - p2.ry) < 1e-3f && fabsf(p.rz - p2.rz) < 1e-3f);

  // 6) rotLog/rotExp oda-vissza, 180 fok közelében is
  const float angs[] = {0.0f, 0.001f, 0.5f, 2.0f, 3.1f, 3.1415f};
  for (float a : angs) {
    const float w[3] = {0.6f * a, -0.64f * a, 0.48f * a};  // egységvektor irányú
    float R[9], w2[3], R2[9];
    kin::rotExp(w, R);
    kin::rotLog(R, w2);
    kin::rotExp(w2, R2);
    for (int i = 0; i < 9; i++) assert(fabsf(R[i] - R2[i]) < 2e-3f);
  }
  std::puts("OK");
}
