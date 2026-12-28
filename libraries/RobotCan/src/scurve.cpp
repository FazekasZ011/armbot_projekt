#include "scurve.h"
#include <math.h>

namespace {
// A gyorsító szakasz időzítése adott csúcssebességhez: tj = jerk-idő, tc = állandó gyorsulású idő.
void accTimes(float vpk, float amax, float jmax, float &tj, float &tc) {
  if (vpk >= amax * amax / jmax) {
    tj = amax / jmax;
    tc = (vpk - amax * tj) / amax;
  } else {
    tj = sqrtf(vpk / jmax);
    tc = 0;
  }
}
}  // namespace

void SCurve::begin(float L, float vmax, float amax, float jmax) {
  if (!(vmax > 1e-9f)) vmax = 1e-9f;
  if (!(amax > 1e-9f)) amax = 1e-9f;
  if (!(jmax > 1e-9f)) jmax = 1e-9f;
  L_ = L > 0 ? L : 0;
  total_ = tj_ = tc_ = tacc_ = tv_ = sacc_ = vpk_ = 0;
  if (L_ <= 0) return;
  // a csúcssebesség: vmax, vagy kisebb, ha az út nem elég a gyorsításra és a fékezésre
  float vpk = vmax, tj, tc;
  accTimes(vpk, amax, jmax, tj, tc);
  if (vpk * (2.0f * tj + tc) > L_) {  // 2 * s_acc = vpk * tacc
    float lo = 0, hi = vmax;
    for (int i = 0; i < 60; i++) {
      const float m = 0.5f * (lo + hi);
      accTimes(m, amax, jmax, tj, tc);
      if (m * (2.0f * tj + tc) > L_) hi = m;
      else lo = m;
    }
    vpk = lo;
    accTimes(vpk, amax, jmax, tj, tc);
  }
  vpk_ = vpk;
  tj_ = tj;
  tc_ = tc;
  tacc_ = 2.0f * tj + tc;
  sacc_ = 0.5f * vpk * tacc_;
  tv_ = vpk > 0 ? (L_ - 2.0f * sacc_) / vpk : 0;
  if (tv_ < 0) tv_ = 0;
  j_ = tj_ > 0 ? vpk / (tj_ * (tj_ + tc_)) : jmax;  // a tényleges jerk (a csúcssebességből visszaszámolva)
  a_ = j_ * tj_;
  total_ = 2.0f * tacc_ + tv_;
}

float SCurve::accPos(float t, float *v) const {
  if (t < 0) t = 0;
  if (t > tacc_) t = tacc_;
  float s, vv;
  if (t < tj_) {
    vv = 0.5f * j_ * t * t;
    s = j_ * t * t * t / 6.0f;
  } else if (t < tj_ + tc_) {
    const float u = t - tj_, v1 = 0.5f * j_ * tj_ * tj_, s1 = j_ * tj_ * tj_ * tj_ / 6.0f;
    vv = v1 + a_ * u;
    s = s1 + v1 * u + 0.5f * a_ * u * u;
  } else {
    const float u = t - tj_ - tc_, v1 = 0.5f * j_ * tj_ * tj_, s1 = j_ * tj_ * tj_ * tj_ / 6.0f;
    const float v2 = v1 + a_ * tc_, s2 = s1 + v1 * tc_ + 0.5f * a_ * tc_ * tc_;
    vv = v2 + a_ * u - 0.5f * j_ * u * u;
    s = s2 + v2 * u + 0.5f * a_ * u * u - j_ * u * u * u / 6.0f;
  }
  if (v) *v = vv;
  return s;
}

float SCurve::pos(float t) const {
  if (total_ <= 0 || t >= total_) return L_;
  if (t <= 0) return 0;
  float s;
  if (t < tacc_) s = accPos(t, nullptr);
  else if (t <= tacc_ + tv_) s = sacc_ + vpk_ * (t - tacc_);
  else s = L_ - accPos(total_ - t, nullptr);
  return s < 0 ? 0 : (s > L_ ? L_ : s);
}

float SCurve::vel(float t) const {
  if (total_ <= 0 || t <= 0 || t >= total_) return 0;
  float v;
  if (t < tacc_) accPos(t, &v);
  else if (t <= tacc_ + tv_) v = vpk_;
  else accPos(total_ - t, &v);
  return v;
}
