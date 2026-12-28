#include <cassert>
#include <cmath>
#include <cstdio>
#include "linear_path.h"

static float dist(const kin::Frame &a, const kin::Frame &b) {
  return sqrtf(powf(a.p[0] - b.p[0], 2) + powf(a.p[1] - b.p[1], 2) + powf(a.p[2] - b.p[2], 2));
}

int main() {
  const float z[6] = {0, 0, 0, 0, 0, 0};
  kin::Frame a;
  kin::forwardFrame(z, a);
  kin::Frame b = a;
  b.p[0] += 100;  // 100 mm +X

  LinearPath lp;
  lp.begin(a, b, 50, 90, 200);
  // trapéz: gyorsulás 0,25 s alatt 6,25 mm, fékezés ugyanennyi, közte 87,5 mm 50 mm/s-mal => 0,5 + 1,75 s
  assert(fabsf(lp.duration() - 2.25f) < 1e-3f);
  assert(dist(lp.at(0), a) < 1e-4f);
  assert(dist(lp.at(2.25f), b) < 1e-4f && dist(lp.at(5.0f), b) < 1e-4f);
  assert(fabsf(lp.at(1.125f).p[0] - a.p[0] - 50.0f) < 1e-3f);  // középen a fél út

  // monoton és a sebesség sehol sem haladja meg a beállítottat
  float prev = 0, maxV = 0;
  for (float t = 0; t <= 2.25f; t += 0.01f) {
    const float x = lp.at(t).p[0] - a.p[0];
    assert(x >= prev - 1e-4f);
    const float v = (x - prev) / 0.01f;
    if (t > 0 && v > maxV) maxV = v;
    prev = x;
  }
  std::printf("max seb %.2f mm/s\n", maxV);
  assert(maxV < 50.5f);

  // S-görbe (jerk-korlát): kicsit hosszabb, a végpont és a középpont ugyanaz
    lp.begin(a, b, 50, 90, 200, 1600);
  assert(lp.duration() > 2.25f && lp.duration() < 2.5f);
  assert(dist(lp.at(lp.duration()), b) < 1e-4f && dist(lp.at(0), a) < 1e-4f);
  assert(fabsf(lp.at(lp.duration() / 2).p[0] - a.p[0] - 50.0f) < 1e-2f);
  assert(lp.at(0.02f).p[0] - a.p[0] < 0.05f);  // a trapéz 0,04 mm-t tenne meg: az S-görbe lágyabban indul

  // rövid mozgás: háromszög profil
  b = a;
  b.p[2] += 5;
  lp.begin(a, b, 50, 90, 200);
  assert(fabsf(lp.duration() - 2.0f * sqrtf(5.0f / 200.0f)) < 1e-4f);
  assert(dist(lp.at(lp.duration()), b) < 1e-4f);

  // nincs mozgás
  lp.begin(a, a, 50, 90, 200);
  assert(lp.duration() == 0 && lp.done(0));

  // tiszta forgás: 90 fok Z körül, 90 fok/s => a forgás dominál
  float R90[9], w[3] = {0, 0, 1.5707963f};
  kin::rotExp(w, R90);
  kin::Frame c = a;
  kin::rotMul(R90, a.R, c.R);
  lp.begin(a, c, 50, 90, 1000);
  assert(lp.angleDeg() > 89.9f && lp.angleDeg() < 90.1f);
  assert(lp.duration() > 1.0f);
  kin::Frame mid = lp.at(lp.duration() / 2);
  kin::Pose pm = kin::frameToPose(mid), p0 = kin::frameToPose(a), p1 = kin::frameToPose(c);
  assert(fabsf(pm.rz - 0.5f * (p0.rz + p1.rz)) < 0.5f || fabsf(fabsf(pm.rz - 0.5f * (p0.rz + p1.rz)) - 360) < 0.5f);

  // az IK végigköveti az egyenes pályát (a TCP az egyenesen marad)
  const float q0[6] = {10, -25, 50, 0, -20, 0};
  const float mn[6] = {-170, -90, -140, -170, -120, -170}, mx[6] = {170, 90, 140, 170, 120, 170};
  kin::Frame fa;
  kin::forwardFrame(q0, fa);
  kin::Frame fb = fa;
  fb.p[0] -= 90;  // befelé a hatótávból, nem a kinyújtott szingularitás felé
  fb.p[2] += 40;
  lp.begin(fa, fb, 60, 90, 300);
  float q[6], qn[6], maxLine = 0, maxJump = 0;
  for (int i = 0; i < 6; i++) q[i] = q0[i];
  for (float t = 0; t <= lp.duration() + 0.02f; t += 0.02f) {
    kin::Frame target = lp.at(t);
    float em2, ed2;
    const bool okk = kin::inverse(target, q, mn, mx, qn, &em2, &ed2, 12);
    if (!okk) std::fprintf(stderr, "t=%.2f em=%.3f ed=%.3f\n", t, em2, ed2);
    assert(okk);
    kin::Frame g;
    kin::forwardFrame(qn, g);
    // távolság az egyenestől
    float u[3], s[3];
    for (int i = 0; i < 3; i++) { u[i] = fb.p[i] - fa.p[i]; s[i] = g.p[i] - fa.p[i]; }
    const float L = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
    const float proj = (s[0] * u[0] + s[1] * u[1] + s[2] * u[2]) / L;
    float d2 = s[0] * s[0] + s[1] * s[1] + s[2] * s[2] - proj * proj;
    if (d2 < 0) d2 = 0;
    if (sqrtf(d2) > maxLine) maxLine = sqrtf(d2);
    for (int i = 0; i < 6; i++) { const float j = fabsf(qn[i] - q[i]); if (j > maxJump) maxJump = j; q[i] = qn[i]; }
  }
  std::printf("max eltérés az egyenestől %.4f mm, max ízületi ugrás tickenként %.3f fok\n", maxLine, maxJump);
  assert(maxLine < 0.05f);
  assert(maxJump < 3.0f);
  std::puts("OK");
}
