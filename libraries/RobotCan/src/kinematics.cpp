#include "kinematics.h"
#include <math.h>

namespace {
KinProfile g_profile = KinProfile::CAD;

const KinModel &sweepModel() {
  // A Sweep Sync 15 mért pózából illesztve (max 0,05 mm / 0,05 fok a mért pózokon).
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

const KinModel &cadModel() {
  // A gyártó STEP-modelljének csapágy- és motortengelyeiből (Sweep Sync koordinátarendszerbe forgatva);
  // a J2-J4 távolság (330 mm) a valódi karon igazolt. A TCP 95,9 mm-re van a J5 tengelytől a J6 tengely mentén
  // (a Sweep Sync értéke), a markoló mérése után finomítandó.
  static const KinModel M = {
      {{{0, 0, 1}, {0, 0, 0}},
       {{0, -1, 0}, {0, 0, 130.0f}},
       {{0, 1, 0}, {0, 0, 295.0f}},
       {{0, -1, 0}, {0, 0, 460.0f}},
       {{0, 0, 1}, {0, -71.2f, 460.0f}},
       {{0, 1, 0}, {0, 24.7f, 605.0f}}},
      {1, 0, 0, 0, 0, 1, 0, -1, 0},
      {0, 24.7f, 605.0f},
      {{{0, 0, 0}, 0},
       {{0, 0, 130.0f}, 1},
       {{0, 0, 295.0f}, 2},
       {{0, 0, 460.0f}, 3},
       {{0, -71.2f, 460.0f}, 3},
       {{0, -71.2f, 605.0f}, 4},
       {{0, 24.7f, 605.0f}, 6}}};
  return M;
}
}  // namespace

void kinSetProfile(KinProfile p) { g_profile = p; }
KinProfile kinProfile() { return g_profile; }
const KinModel &kinModel() { return g_profile == KinProfile::SWEEP ? sweepModel() : cadModel(); }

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


namespace {

const float PI_F = 3.14159265358979f;
const float DEG2RAD = PI_F / 180.0f;
const float RAD2DEG = 180.0f / PI_F;

void eulerToR(float rxDeg, float ryDeg, float rzDeg, float R[9]) {
  const float cx = cosf(rxDeg * DEG2RAD), sx = sinf(rxDeg * DEG2RAD);
  const float cy = cosf(ryDeg * DEG2RAD), sy = sinf(ryDeg * DEG2RAD);
  const float cz = cosf(rzDeg * DEG2RAD), sz = sinf(rzDeg * DEG2RAD);
  // R = Rz * Ry * Rx
  R[0] = cz * cy; R[1] = cz * sy * sx - sz * cx; R[2] = cz * sy * cx + sz * sx;
  R[3] = sz * cy; R[4] = sz * sy * sx + cz * cx; R[5] = sz * sy * cx - cz * sx;
  R[6] = -sy;     R[7] = cy * sx;                R[8] = cy * cx;
}

// 6x6 lineáris egyenlet, részleges főelem-választással. false: szinguláris.
bool solve6(float A[6][6], float b[6]) {
  for (int c = 0; c < 6; c++) {
    int piv = c;
    for (int r = c + 1; r < 6; r++)
      if (fabsf(A[r][c]) > fabsf(A[piv][c])) piv = r;
    if (fabsf(A[piv][c]) < 1e-12f) return false;
    if (piv != c) {
      for (int k = 0; k < 6; k++) { const float t = A[c][k]; A[c][k] = A[piv][k]; A[piv][k] = t; }
      const float t = b[c]; b[c] = b[piv]; b[piv] = t;
    }
    for (int r = c + 1; r < 6; r++) {
      const float f = A[r][c] / A[c][c];
      for (int k = c; k < 6; k++) A[r][k] -= f * A[c][k];
      b[r] -= f * b[c];
    }
  }
  for (int r = 5; r >= 0; r--) {
    float s = b[r];
    for (int k = r + 1; k < 6; k++) s -= A[r][k] * b[k];
    b[r] = s / A[r][r];
  }
  return true;
}

const float ANG_SCALE = 100.0f;  // a szöghibát mm/rad-ra váltjuk, hogy a két hiba azonos súlyú legyen

}  // namespace

Frame poseToFrame(const Pose &p) {
  Frame f;
  eulerToR(p.rx, p.ry, p.rz, f.R);
  f.p[0] = p.x; f.p[1] = p.y; f.p[2] = p.z;
  return f;
}

Pose frameToPose(const Frame &f) {
  Pose o;
  o.x = f.p[0]; o.y = f.p[1]; o.z = f.p[2];
  float r20 = f.R[6];
  if (r20 > 1.0f) r20 = 1.0f;
  if (r20 < -1.0f) r20 = -1.0f;
  o.ry = -asinf(r20) * RAD2DEG;
  o.rx = atan2f(f.R[7], f.R[8]) * RAD2DEG;
  o.rz = atan2f(f.R[3], f.R[0]) * RAD2DEG;
  return o;
}

void forwardFrame(const float q[6], Frame &out) {
  const KinModel &m = kinModel();
  Tf cum = identity();
  for (size_t k = 0; k < KIN_JOINTS; k++) cum = mul(cum, screw(m.axis[k], q[k] * DEG2RAD));
  Tf M0 = identity();
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) M0.R[i][j] = m.r0[i * 3 + j];
    M0.p[i] = m.p0[i];
  }
  const Tf T = mul(cum, M0);
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) out.R[i * 3 + j] = T.R[i][j];
    out.p[i] = T.p[i];
  }
}

void rotMul(const float a[9], const float b[9], float out[9]) {
  float t[9];
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) t[i * 3 + j] = a[i * 3] * b[j] + a[i * 3 + 1] * b[3 + j] + a[i * 3 + 2] * b[6 + j];
  for (int i = 0; i < 9; i++) out[i] = t[i];
}

void rotTranspose(const float a[9], float out[9]) {
  float t[9];
  for (int i = 0; i < 3; i++)
    for (int j = 0; j < 3; j++) t[i * 3 + j] = a[j * 3 + i];
  for (int i = 0; i < 9; i++) out[i] = t[i];
}

void rotLog(const float R[9], float w[3]) {
  float c = (R[0] + R[4] + R[8] - 1.0f) * 0.5f;
  if (c > 1.0f) c = 1.0f;
  if (c < -1.0f) c = -1.0f;
  const float v[3] = {R[7] - R[5], R[2] - R[6], R[3] - R[1]};  // 2 sin(a) * tengely
  const float s2 = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);  // 2 sin(a)
  const float ang = atan2f(s2 * 0.5f, c);
  if (s2 > 1e-4f) {
    const float k = ang / s2;
    for (int i = 0; i < 3; i++) w[i] = v[i] * k;
  } else if (c > 0) {
    for (int i = 0; i < 3; i++) w[i] = v[i] * 0.5f;  // kis szög: a ~ sin(a)
  } else {
    // 180 fok közelében a tengely az átlóból jön: R ~ 2 n n^T - I
    float n[3];
    int k = 0;
    for (int i = 1; i < 3; i++)
      if (R[i * 4] > R[k * 4]) k = i;
    const float d = sqrtf(fmaxf((R[k * 4] + 1.0f) * 0.5f, 1e-12f));
    n[k] = d;
    for (int i = 0; i < 3; i++)
      if (i != k) n[i] = (R[k * 3 + i] + R[i * 3 + k]) / (4.0f * d);
    // előjel: egyezzen az antiszimmetrikus résszel, ha az van
    if (n[0] * v[0] + n[1] * v[1] + n[2] * v[2] < 0) for (int i = 0; i < 3; i++) n[i] = -n[i];
    for (int i = 0; i < 3; i++) w[i] = n[i] * ang;
  }
}

void rotExp(const float w[3], float R[9]) {
  const float th = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
  if (th < 1e-9f) {
    for (int i = 0; i < 9; i++) R[i] = (i % 4 == 0) ? 1.0f : 0.0f;
    return;
  }
  const float x = w[0] / th, y = w[1] / th, z = w[2] / th;
  const float c = cosf(th), s = sinf(th), t = 1.0f - c;
  R[0] = c + x * x * t;     R[1] = x * y * t - z * s; R[2] = x * z * t + y * s;
  R[3] = y * x * t + z * s; R[4] = c + y * y * t;     R[5] = y * z * t - x * s;
  R[6] = z * x * t - y * s; R[7] = z * y * t + x * s; R[8] = c + z * z * t;
}

Frame interpolate(const Frame &a, const Frame &b, float s) {
  Frame o;
  for (int i = 0; i < 3; i++) o.p[i] = a.p[i] + (b.p[i] - a.p[i]) * s;
  float at[9], rel[9], w[3], rs[9];
  rotTranspose(a.R, at);
  rotMul(at, b.R, rel);  // a^T b: a-hoz képesti elfordulás
  rotLog(rel, w);
  for (int i = 0; i < 3; i++) w[i] *= s;
  rotExp(w, rs);
  rotMul(a.R, rs, o.R);
  return o;
}

bool inverse(const Frame &target, const float qStart[6], const float minDeg[6], const float maxDeg[6],
             float q[6], float *errMm, float *errDeg, int maxIter) {
  const KinModel &m = kinModel();
  float qr[6];  // radián
  for (int i = 0; i < 6; i++) {
    float v = qStart[i];
    if (minDeg && v < minDeg[i]) v = minDeg[i];
    if (maxDeg && v > maxDeg[i]) v = maxDeg[i];
    qr[i] = v * DEG2RAD;
  }

  float bestQ[6], bestScore = 1e30f, bestMm = 1e30f, bestDeg = 1e30f;
  bool ok = false;

  for (int it = 0; it <= maxIter; it++) {
    // előre kinematika az ízületi Jacobi-hoz
    Tf cum[KIN_JOINTS + 1];
    cum[0] = identity();
    for (size_t k = 0; k < KIN_JOINTS; k++) cum[k + 1] = mul(cum[k], screw(m.axis[k], qr[k]));
    Tf M0 = identity();
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 3; j++) M0.R[i][j] = m.r0[i * 3 + j];
      M0.p[i] = m.p0[i];
    }
    const Tf T = mul(cum[KIN_JOINTS], M0);
    float Rc[9];
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 3; j++) Rc[i * 3 + j] = T.R[i][j];

    // hiba: pozíció + forgatásvektor (világ koordinátában)
    float rct[9], rel[9], w[3];
    rotTranspose(Rc, rct);
    rotMul(target.R, rct, rel);
    rotLog(rel, w);
    float e[6] = {target.p[0] - T.p[0], target.p[1] - T.p[1], target.p[2] - T.p[2], w[0] * ANG_SCALE,
                  w[1] * ANG_SCALE, w[2] * ANG_SCALE};
    const float eMm = sqrtf(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
    const float eDeg = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]) * RAD2DEG;
    const float score = eMm + eDeg * (ANG_SCALE * DEG2RAD);
    if (score < bestScore) {
      bestScore = score;
      bestMm = eMm;
      bestDeg = eDeg;
      for (int i = 0; i < 6; i++) bestQ[i] = qr[i];
    }
    if (eMm < 0.02f && eDeg < 0.02f) {
      ok = true;
      break;
    }
    if (it == maxIter) break;

    // Jacobi (6x6): oszlop k = a k. tengely
    float J[6][6];
    for (size_t k = 0; k < KIN_JOINTS; k++) {
      float wk[3], pk[3];
      for (int i = 0; i < 3; i++) {
        wk[i] = cum[k].R[i][0] * m.axis[k].w[0] + cum[k].R[i][1] * m.axis[k].w[1] + cum[k].R[i][2] * m.axis[k].w[2];
        pk[i] = cum[k].p[i];
        for (int j = 0; j < 3; j++) pk[i] += cum[k].R[i][j] * m.axis[k].p[j];
      }
      const float d[3] = {T.p[0] - pk[0], T.p[1] - pk[1], T.p[2] - pk[2]};
      J[0][k] = wk[1] * d[2] - wk[2] * d[1];
      J[1][k] = wk[2] * d[0] - wk[0] * d[2];
      J[2][k] = wk[0] * d[1] - wk[1] * d[0];
      J[3][k] = wk[0] * ANG_SCALE;
      J[4][k] = wk[1] * ANG_SCALE;
      J[5][k] = wk[2] * ANG_SCALE;
    }

    float en = eMm + eDeg * (ANG_SCALE * DEG2RAD);
    float lam2 = 0.01f * en;
    if (lam2 < 1e-4f) lam2 = 1e-4f;
    if (lam2 > 4.0f) lam2 = 4.0f;

    bool frozen[6] = {false, false, false, false, false, false};
    float dq[6] = {0, 0, 0, 0, 0, 0};
    for (int pass = 0; pass < 3; pass++) {
      float A[6][6], y[6];
      for (int r = 0; r < 6; r++) {
        for (int c = 0; c < 6; c++) {
          float s = 0;
          for (int k = 0; k < 6; k++)
            if (!frozen[k]) s += J[r][k] * J[c][k];
          A[r][c] = s + (r == c ? lam2 : 0.0f);
        }
        y[r] = e[r];
      }
      if (!solve6(A, y)) break;
      for (int k = 0; k < 6; k++) {
        dq[k] = 0;
        if (frozen[k]) continue;
        for (int r = 0; r < 6; r++) dq[k] += J[r][k] * y[r];
      }
      float mx = 0;
      for (int k = 0; k < 6; k++)
        if (fabsf(dq[k]) > mx) mx = fabsf(dq[k]);
      if (mx > 0.25f) {
        const float f = 0.25f / mx;
        for (int k = 0; k < 6; k++) dq[k] *= f;
      }
      // a határon álló, kifelé mozdulni akaró ízületeket befagyasztjuk, és újraszámolunk
      bool again = false;
      for (int k = 0; k < 6; k++) {
        if (frozen[k]) continue;
        const float nq = qr[k] + dq[k];
        if ((minDeg && nq < minDeg[k] * DEG2RAD - 1e-7f) || (maxDeg && nq > maxDeg[k] * DEG2RAD + 1e-7f)) {
          const bool atMin = minDeg && qr[k] <= minDeg[k] * DEG2RAD + 1e-6f && dq[k] < 0;
          const bool atMax = maxDeg && qr[k] >= maxDeg[k] * DEG2RAD - 1e-6f && dq[k] > 0;
          if (atMin || atMax) {
            frozen[k] = true;
            again = true;
          }
        }
      }
      if (!again) break;
    }
    for (int k = 0; k < 6; k++) {
      float nq = qr[k] + dq[k];
      if (minDeg && nq < minDeg[k] * DEG2RAD) nq = minDeg[k] * DEG2RAD;
      if (maxDeg && nq > maxDeg[k] * DEG2RAD) nq = maxDeg[k] * DEG2RAD;
      qr[k] = nq;
    }
  }

  for (int i = 0; i < 6; i++) q[i] = bestQ[i] * RAD2DEG;
  if (errMm) *errMm = bestMm;
  if (errDeg) *errDeg = bestDeg;
  return ok;
}

bool inverse(const Pose &target, const float qStart[6], const float minDeg[6], const float maxDeg[6],
             float q[6], float *errMm, float *errDeg, int maxIter) {
  return inverse(poseToFrame(target), qStart, minDeg, maxDeg, q, errMm, errDeg, maxIter);
}

}  // namespace kin
