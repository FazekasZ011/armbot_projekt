#include "linear_path.h"
#include <math.h>

void LinearPath::begin(const kin::Frame &a, const kin::Frame &b, float mmPerS, float degPerS, float accel, float jerk) {
  a_ = a;
  b_ = b;
  if (mmPerS < 1.0f) mmPerS = 1.0f;
  if (degPerS < 1.0f) degPerS = 1.0f;
  if (accel < 10.0f) accel = 10.0f;
  const float d[3] = {b.p[0] - a.p[0], b.p[1] - a.p[1], b.p[2] - a.p[2]};
  distMm_ = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
  float at[9], rel[9], w[3];
  kin::rotTranspose(a.R, at);
  kin::rotMul(at, b.R, rel);
  kin::rotLog(rel, w);
  angDeg_ = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]) * 57.29577951f;
  const float angAsMm = angDeg_ * (mmPerS / degPerS);  // a forgás ennyi mm-nek felel meg az időben
  len_ = distMm_ > angAsMm ? distMm_ : angAsMm;
  v_ = mmPerS;
  acc_ = accel;
  if (len_ < 1e-4f) {
    ta_ = 0;
    total_ = 0;
    return;
  }
  smooth_ = jerk > 0;
  if (smooth_) {
    sc_.begin(len_, v_, acc_, jerk);
    total_ = sc_.duration();
    return;
  }
  ta_ = v_ / acc_;
  const float da = 0.5f * acc_ * ta_ * ta_;
  if (len_ < 2.0f * da) {  // háromszög profil: nem éri el a végsebességet
    ta_ = sqrtf(len_ / acc_);
    total_ = 2.0f * ta_;
  } else {
    total_ = 2.0f * ta_ + (len_ - 2.0f * da) / v_;
  }
}

float LinearPath::progress(float t) const {
  if (total_ <= 0 || t >= total_) return 1.0f;
  if (t <= 0) return 0.0f;
  if (smooth_) {
    const float s = sc_.pos(t) / len_;
    return s < 0 ? 0 : (s > 1 ? 1 : s);
  }
  float d;
  const float vpk = acc_ * ta_;
  if (t < ta_) {
    d = 0.5f * acc_ * t * t;
  } else if (t > total_ - ta_) {
    const float r = total_ - t;
    d = len_ - 0.5f * acc_ * r * r;
  } else {
    d = 0.5f * acc_ * ta_ * ta_ + vpk * (t - ta_);
  }
  const float s = d / len_;
  return s < 0 ? 0 : (s > 1 ? 1 : s);
}

kin::Frame LinearPath::at(float t) const { return kin::interpolate(a_, b_, progress(t)); }
