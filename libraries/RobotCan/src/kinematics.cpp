#include "kinematics.h"
#include <math.h>

const KinModel &kinModel() {
  static const KinModel M = {
      {{{0, 0, 1}, {0, 0, 0}},
       {{0, -1, 0}, {0, 0, 118.5f}},
       {{0, 1, 0}, {0, 0, 280.5f}},
       {{0, -1, 0}, {0, 0, 442.5f}},
       {{0, 0, 1}, {0, -70.0f, 442.5f}},
       {{0, 1, 0}, {0, 25.9f, 581.5f}}},
      {1, 0, 0, 0, 0, 1, 0, -1, 0},
      {0, 25.9f, 581.5f},
      {{{0, 0, 0}, 0},
       {{0, 0, 118.5f}, 1},
       {{0, 0, 280.5f}, 2},
       {{0, 0, 442.5f}, 3},
       {{0, -70.0f, 442.5f}, 3},
       {{0, -70.0f, 581.5f}, 4},
       {{0, 25.9f, 581.5f}, 6}}};
  return M;
}

namespace kin {
namespace {

struct Tf {
  float R[3][3];
  float p[3];
};

Tf identity() {
  Tf t{};
  for (int i = 0; i < 3; i++) t.R[i][i] = 1.0f;
  return t;
}

// Forgatás az 'a' tengely körül (átmegy az a.p ponton) qRad szöggel.
Tf screw(const KinAxis &a, float qRad) {
  const float c = cosf(qRad), s = sinf(qRad), t = 1.0f - c;
  const float x = a.w[0], y = a.w[1], z = a.w[2];
  const float R[3][3] = {{c + x * x * t, x * y * t - z * s, x * z * t + y * s},
                         {y * x * t + z * s, c + y * y * t, y * z * t - x * s},
                         {z * x * t - y * s, z * y * t + x * s, c + z * z * t}};
  Tf r;
  for (int i = 0; i < 3; i++) {
    float rp = 0;
    for (int j = 0; j < 3; j++) {
      r.R[i][j] = R[i][j];
      rp += R[i][j] * a.p[j];
    }
    r.p[i] = a.p[i] - rp;
  }
  return r;
}

Tf mul(const Tf &a, const Tf &b) {
  Tf r;
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      r.R[i][j] = 0;
      for (int k = 0; k < 3; k++) r.R[i][j] += a.R[i][k] * b.R[k][j];
    }
    r.p[i] = a.p[i];
    for (int k = 0; k < 3; k++) r.p[i] += a.R[i][k] * b.p[k];
  }
  return r;
}

}  // namespace

void forward(const float q[6], Pose &out, float pts[KIN_DRAW_POINTS][3]) {
  const KinModel &m = kinModel();
  const float DEG = 3.14159265358979f / 180.0f;

  Tf cum[KIN_JOINTS + 1];  // cum[k]: az első k ízület átalakítása
  cum[0] = identity();
  for (size_t k = 0; k < KIN_JOINTS; k++) cum[k + 1] = mul(cum[k], screw(m.axis[k], q[k] * DEG));

  if (pts) {
    for (size_t i = 0; i < KIN_DRAW_POINTS; i++) {
      const Tf &t = cum[m.draw[i].k];
      for (int r = 0; r < 3; r++) {
        pts[i][r] = t.p[r];
        for (int c = 0; c < 3; c++) pts[i][r] += t.R[r][c] * m.draw[i].p[c];
      }
    }
  }

  Tf M0 = identity();
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) M0.R[i][j] = m.r0[i * 3 + j];
    M0.p[i] = m.p0[i];
  }
  const Tf T = mul(cum[KIN_JOINTS], M0);
  out.x = T.p[0];
  out.y = T.p[1];
  out.z = T.p[2];
  float r20 = T.R[2][0];
  if (r20 > 1.0f) r20 = 1.0f;
  if (r20 < -1.0f) r20 = -1.0f;
  out.ry = -asinf(r20) / DEG;
  out.rx = atan2f(T.R[2][1], T.R[2][2]) / DEG;
  out.rz = atan2f(T.R[1][0], T.R[0][0]) / DEG;
}

}  // namespace kin
