#pragma once
#include <stddef.h>
#include <stdint.h>

// Armold kinematikai modell. A paramétereket a Sweep Sync 15 mért pózából illesztettük
// (docs/kinematics.md); a modell a nem illesztett pózokat is 0,1 mm / 0,1 fok alatt találja el.
// Koordinátarendszer: origó a talp alján a J1 tengelyén, Z felfelé. Szögek fokban, hosszak mm-ben.
constexpr size_t KIN_JOINTS = 6;
constexpr size_t KIN_DRAW_POINTS = 7;

struct KinAxis {
  float w[3];  // forgástengely iránya (pozitív szög = jobbkéz-szabály szerint)
  float p[3];  // a tengely egy pontja (nullhelyzetben)
};

struct KinDrawPoint {
  float p[3];  // pont nullhelyzetben
  uint8_t k;   // hány ízület (J1-től) mozgatja a pontot
};

struct KinModel {
  KinAxis axis[KIN_JOINTS];
  float r0[9];  // a szerszám nullhelyzeti állása (sorfolytonos 3x3)
  float p0[3];  // a szerszámközép nullhelyzetben
  KinDrawPoint draw[KIN_DRAW_POINTS];
};

const KinModel &kinModel();

namespace kin {

struct Pose {
  float x, y, z;      // mm
  float rx, ry, rz;   // fok, R = Rz(rz) * Ry(ry) * Rx(rx)
};

// q: a 6 ízületi szög fokban. pts (nem kötelező): a kinModel().draw pontjai a q szerinti helyzetben.
void forward(const float q[6], Pose &out, float pts[KIN_DRAW_POINTS][3] = nullptr);

}  // namespace kin
