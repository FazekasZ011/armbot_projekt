#pragma once
#include "kinematics.h"
#include "scurve.h"

// Egyenes vonalú TCP-pálya jerk-korlátos (S-görbe) sebességprofillal; jerk = 0 esetén a trapéz profil. A helyzet lineárisan, az állás slerp-pel halad,
// a kettő egyszerre indul és érkezik. A pályát a brain tick-enként mintavételezi, és IK-val viszi ízületi szögre.
class LinearPath {
 public:
  // mmPerS: TCP sebesség, degPerS: forgási sebesség, accel: mm/s^2 (a forgás ugyanilyen arányban gyorsul)
  void begin(const kin::Frame &a, const kin::Frame &b, float mmPerS, float degPerS, float accel, float jerk = 0);
  float duration() const { return total_; }
  bool done(float t) const { return t >= total_; }
  kin::Frame at(float t) const;
  float lengthMm() const { return distMm_; }
  float angleDeg() const { return angDeg_; }

 private:
  float progress(float t) const;  // 0..1
  kin::Frame a_{}, b_{};
  float distMm_ = 0, angDeg_ = 0;
  float len_ = 0;     // effektív hossz mm-ben (helyzet vagy a forgásból átszámolt, amelyik nagyobb)
  float v_ = 1, acc_ = 1, ta_ = 0, total_ = 0;
  bool smooth_ = false;
  SCurve sc_;
};
