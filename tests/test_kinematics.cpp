#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "json_out.h"
#include "kinematics.h"

// Sweep Sync mérések: q (fok) -> X, Y, Z (mm), RX, RY, RZ (fok). Az utolsó kettő nem szerepelt az illesztésben.
struct Case { float q[6]; float m[6]; };
static const Case CASES[] = {
    {{0, 0, 0, 0, 0, 0}, {-0.0f, 25.9f, 581.5f, -90.0f, -0.0f, 0.0f}},
    {{45, 0, 0, 0, 0, 0}, {-18.3f, 18.3f, 581.5f, -90.0f, -0.0f, 45.0f}},
    {{-45, 0, 0, 0, 0, 0}, {18.3f, 18.3f, 581.5f, -90.0f, -0.0f, -45.0f}},
    {{0, 45, 0, 0, 0, 0}, {-327.4f, 25.9f, 445.9f, -90.0f, -45.0f, 0.0f}},
    {{0, -45, 0, 0, 0, 0}, {327.4f, 25.9f, 445.9f, -90.0f, 45.0f, 0.0f}},
    {{0, 0, 45, 0, 0, 0}, {212.8f, 25.9f, 493.3f, -90.0f, 45.0f, 0.0f}},
    {{0, 0, -45, 0, 0, 0}, {-212.8f, 25.9f, 493.3f, -90.0f, -45.0f, 0.0f}},
    {{0, 0, 0, 45, 0, 0}, {-98.3f, 25.9f, 540.8f, -90.0f, -45.0f, 0.0f}},
    {{0, 0, 0, -45, 0, 0}, {98.3f, 25.9f, 540.8f, -90.0f, 45.0f, 0.0f}},
    {{0, 0, 0, 0, 45, 0}, {-67.8f, -2.2f, 581.5f, -90.0f, -0.0f, 45.0f}},
    {{0, 0, 0, 0, -45, 0}, {67.8f, -2.2f, 581.5f, -90.0f, -0.0f, -45.0f}},
    {{0, 0, 0, 0, 0, 45}, {-0.0f, 25.9f, 581.5f, -90.0f, 45.0f, 0.0f}},
    {{0, 0, 0, 0, 0, -45}, {-0.0f, 25.9f, 581.5f, -90.0f, -45.0f, 0.0f}},
    {{30, -20, 40, 10, -30, 50}, {281.9f, 177.8f, 404.3f, 166.1f, 66.8f, -95.5f}},
    {{-45, 30, -60, 70, 20, -40}, {-169.4f, 197.9f, 117.0f, 97.2f, 21.0f, 118.7f}},
};

static float angDiff(float a, float b) {
  float d = fmodf(a - b + 540.0f, 360.0f) - 180.0f;
  return fabsf(d);
}

int main() {
  // 1) a Sweep Sync mérések a SWEEP profillal (az illesztő modell regressziója)
  kinSetProfile(KinProfile::SWEEP);
  float maxPos = 0, maxAng = 0;
  for (const Case &c : CASES) {
    kin::Pose p;
    kin::forward(c.q, p);
    const float e[3] = {fabsf(p.x - c.m[0]), fabsf(p.y - c.m[1]), fabsf(p.z - c.m[2])};
    const float a[3] = {angDiff(p.rx, c.m[3]), angDiff(p.ry, c.m[4]), angDiff(p.rz, c.m[5])};
    for (int i = 0; i < 3; i++) {
      if (e[i] > maxPos) maxPos = e[i];
      if (a[i] > maxAng) maxAng = a[i];
    }
  }
  std::printf("max pozicio hiba %.3f mm, max szog hiba %.3f fok\n", maxPos, maxAng);
  assert(maxPos < 0.15f);
  assert(maxAng < 0.1f);

  // 2) CAD profil (alap): a STEP geometriája, a J2-J4 távolság 330 mm a valódi karon mérve
  kinSetProfile(KinProfile::CAD);
  {
    const KinModel &m = kinModel();
    assert(m.axis[1].p[2] == 130.0f && m.axis[3].p[2] == 460.0f);
    assert(fabsf((m.axis[3].p[2] - m.axis[1].p[2]) - 330.0f) < 1e-3f);
    assert(fabsf(m.axis[2].p[2] - m.axis[1].p[2] - 165.0f) < 1e-3f);
    const float z[6] = {0, 0, 0, 0, 0, 0};
    kin::Pose p0;
    kin::forward(z, p0);
    assert(fabsf(p0.x) < 1e-3f && fabsf(p0.y - 24.7f) < 1e-3f && fabsf(p0.z - 605.0f) < 1e-3f);
    assert(fabsf(p0.rx + 90.0f) < 1e-3f && fabsf(p0.ry) < 1e-3f && fabsf(p0.rz) < 1e-3f);
    kin::Pose p1;  // J2 +45: a vállcsukló körüli forgás, a TCP 605-130 = 475 mm sugáron
    const float q2[6] = {0, 45, 0, 0, 0, 0};
    kin::forward(q2, p1);
    assert(fabsf(p1.x + 475.0f * 0.70710678f) < 0.05f && fabsf(p1.y - 24.7f) < 0.05f && fabsf(p1.z - (130.0f + 475.0f * 0.70710678f)) < 0.05f);
  }

  // a rajzolt pontok utolsó eleme a TCP, az első a talp
  float q[6] = {30, -20, 40, 10, -30, 50}, pts[KIN_DRAW_POINTS][3];
  kin::Pose p;
  kin::forward(q, p, pts);
  assert(fabsf(pts[KIN_DRAW_POINTS - 1][0] - p.x) < 1e-3f && fabsf(pts[KIN_DRAW_POINTS - 1][1] - p.y) < 1e-3f && fabsf(pts[KIN_DRAW_POINTS - 1][2] - p.z) < 1e-3f);
  assert(pts[0][0] == 0 && pts[0][1] == 0 && pts[0][2] == 0);
  assert(fabsf(pts[1][2] - 130.0f) < 1e-3f);  // a J2 pontja a J1 tengelyén áll

  // a böngészőnek küldött modell-JSON pontosan a tests/kin_expected.json
  char b[900];
  assert(buildKinJson(b, sizeof b, kinModel()) > 0);
  std::ifstream f("tests/kin_expected.json");
  std::stringstream ss;
  ss << f.rdbuf();
  std::string exp = ss.str();
  while (!exp.empty() && (exp.back() == '\n' || exp.back() == '\r')) exp.pop_back();
  assert(!exp.empty());
  if (exp != b) std::printf("vart: %s\nkapott: %s\n", exp.c_str(), b);
  assert(exp == b);

  std::puts("OK");
}
