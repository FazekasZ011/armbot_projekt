#include "motion.h"
#include <math.h>

float JointPath::add(Seg &g, const float *from, const float *to, float T, float acc, float jerk) {
  float dmax = 0;
  for (size_t i = 0; i < N; i++) {
    g.d[i] = to[i] - from[i];
    if (fabsf(g.d[i]) > dmax) dmax = fabsf(g.d[i]);
    end_[i] = to[i];
  }
  if (dmax < 0.05f) {
    for (size_t i = 0; i < N; i++) g.d[i] = 0;
    g.on = false;
    return 0;
  }
  if (!(T > 0.05f)) T = 0.05f;
  g.s.begin(1.0f, 1.0f / T, acc / dmax, jerk / dmax);
  g.on = true;
  return g.s.duration();
}

float JointPath::startNew(const float *from, const float *to, float T, float acc, float jerk) {
  seg_[0].on = seg_[1].on = false;
  for (size_t i = 0; i < N; i++) base_[i] = end_[i] = from[i];
  t_ = 0;
  seg_[0].t0 = 0;
  const float dur = add(seg_[0], from, to, T, acc, jerk);
  active_ = seg_[0].on;
  return dur;
}

bool JointPath::chain(const float *to, float T, float acc, float jerk, float *durationOut) {
  if (!canChain()) return false;
  Seg &g = seg_[seg_[0].on ? 1 : 0];
  g.t0 = t_;
  float from[N];
  for (size_t i = 0; i < N; i++) from[i] = end_[i];
  const float dur = add(g, from, to, T, acc, jerk);
  if (durationOut) *durationOut = dur;
  return true;
}

bool JointPath::step(float dt, float *q) {
  if (!active_) {
    for (size_t i = 0; i < N; i++) q[i] = end_[i];
    return false;
  }
  t_ += dt;
  for (size_t i = 0; i < N; i++) q[i] = base_[i];
  bool any = false;
  for (int k = 0; k < 2; k++) {
    Seg &g = seg_[k];
    if (!g.on) continue;
    const float f = g.s.pos(t_ - g.t0);
    for (size_t i = 0; i < N; i++) q[i] += g.d[i] * f;
    if (t_ - g.t0 >= g.s.duration()) {  // kész szakasz: az elmozdulása az alapba olvad
      for (size_t i = 0; i < N; i++) base_[i] += g.d[i];
      g.on = false;
    } else {
      any = true;
    }
  }
  if (!any) {
    for (size_t i = 0; i < N; i++) q[i] = end_[i];
    active_ = false;
  }
  return active_;
}

float jogAdvance(float q, float &v, float dt, float des, float acc, float mn, float mx) {
  float dv = des - v;
  const float lim = acc * dt;
  if (dv > lim) dv = lim;
  if (dv < -lim) dv = -lim;
  v += dv;
  const float brake = v * v / (2.0f * acc);
  if (v > 0 && q + brake >= mx) v = fmaxf(0.0f, v - lim);  // a határ előtt lassít
  if (v < 0 && q - brake <= mn) v = fminf(0.0f, v + lim);
  q += v * dt;
  if (q > mx) { q = mx; v = 0; }
  if (q < mn) { q = mn; v = 0; }
  return q;
}

void CartJog::begin(const float *q) {
  for (size_t i = 0; i < JointPath::N; i++) q_[i] = q[i];
  kin::forwardFrame(q_, f_);
  v_ = 0;
}

CartJog::Result CartJog::step(float dt, int ax, float des, float acc, const float *mn, const float *mx, const float *jointDps,
                              float jump, float *qOut) {
  float dv = des - v_;
  const float lim = acc * dt;
  if (dv > lim) dv = lim;
  if (dv < -lim) dv = -lim;
  v_ += dv;
  float qn[JointPath::N], em, ed;
  kin::Frame g;
  bool ok = false;
  for (int attempt = 0; attempt < 2 && !ok; attempt++) {
    g = f_;
    const float step = v_ * dt;
    if (ax < 3) {
      g.p[ax] += step;
    } else {
      float w[3] = {0, 0, 0}, rd[9];
      w[ax - 3] = step * 0.017453292f;
      kin::rotExp(w, rd);
      kin::rotMul(rd, f_.R, g.R);
    }
    if (!kin::inverse(g, q_, mn, mx, qn, &em, &ed, 12)) return IK_FAIL;
    float r = 0;
    for (size_t i = 0; i < JointPath::N; i++) {
      const float v = fabsf(qn[i] - q_[i]) / (dt * jointDps[i]);
      if (v > r) r = v;
    }
    if (r > 1.0f) v_ /= r;  // túl gyors ízület: lassítjuk a TCP-t
    else ok = true;
  }
  if (!ok) return SPEED_FAIL;
  for (size_t i = 0; i < JointPath::N; i++) {
    if (qn[i] < mn[i]) qn[i] = mn[i];
    if (qn[i] > mx[i]) qn[i] = mx[i];
    if (fabsf(qn[i] - q_[i]) > jump) return JUMP_FAIL;
  }
  for (size_t i = 0; i < JointPath::N; i++) {
    qOut[i] = qn[i];
    q_[i] = qn[i];
  }
  f_ = g;
  return OK;
}
