#include <cassert>
#include <cmath>
#include <cstdio>
#include "scurve.h"

// folyamatos határ: a sebesség, a gyorsulás és a jerk számolása numerikusan
static void check(float L, float vmax, float amax, float jmax) {
  SCurve s;
  s.begin(L, vmax, amax, jmax);
  const float T = s.duration();
  assert(T > 0);
  assert(fabsf(s.pos(0)) < 1e-6f && fabsf(s.pos(T) - L) < 1e-4f * (L > 1 ? L : 1));
  const int N = 400;
  const double dt = T / N;
  double maxV = 0, maxA = 0, maxJ = 0, prevA = 0, prevV = 0, prevP = 0;
  for (int i = 1; i <= N; i++) {
    const double t = dt * i, p = s.pos(static_cast<float>(t)), v = s.vel(static_cast<float>(t));
    assert(p >= prevP - 1e-5 * L);  // monoton
    assert(fabs((p - prevP) / dt - v) < 0.05 * vmax + 1e-3);  // a sebesség a helyzet deriváltja
    const double a = (v - prevV) / dt;
    if (i > 1) maxJ = fmax(maxJ, fabs((a - prevA) / dt));
    maxV = fmax(maxV, v);
    maxA = fmax(maxA, fabs(a));
    prevP = p; prevV = v; prevA = a;
  }
  std::printf("L %.2f: T %.3f s, vmax %.2f (%.2f), amax %.2f (%.2f), jerk %.1f (%.1f)\n", L, T, static_cast<float>(maxV), vmax, static_cast<float>(maxA), amax, static_cast<float>(maxJ), jmax);
  assert(maxV <= vmax * 1.01);
  assert(maxA <= amax * 1.1);
  assert(maxJ <= jmax * 1.3);  // a numerikus derivált a sarkoknál kicsit eltérhet
}

int main() {
  check(100, 50, 200, 1600);   // hosszú: eléri a végsebességet és az állandó gyorsulást
  check(100, 50, 200, 100);    // kis jerk: nem éri el az amax-ot
  check(10, 50, 200, 1600);    // rövid: nem éri el a vmax-ot
  check(0.5f, 50, 200, 1600);  // nagyon rövid
  check(1.0f, 0.4f, 2.0f, 20.0f);  // normalizált út (ízületi szinkron mozgás)
  // 0 út
  SCurve z; z.begin(0, 10, 10, 10); assert(z.duration() == 0 && z.pos(1) == 0);
  // a trapézhoz képest kicsit hosszabb, de legfeljebb a jerk-idők összegével
  SCurve s; s.begin(100, 50, 200, 1600);
  const float trap = 2.25f;  // lásd test_linear_path (trapéz)
  assert(s.duration() > trap && s.duration() < trap + 0.2f);
  std::puts("test_scurve OK");
  return 0;
}
