#pragma once
#include <stddef.h>
#include <stdint.h>

// Armold kinematikai modell (docs/kinematics.md).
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

// A kar két méretprofilja. CAD (alap): a gyártó teljes STEP-modelljéből kiolvasott tengelyek, a J2-J4 tengelytávolságot
// (330 mm) a valódi karon is megmértük. SWEEP: a Sweep Sync kijelzéséből illesztett modell, csak regressziós tesztekhez.
enum class KinProfile : uint8_t { CAD, SWEEP };
void kinSetProfile(KinProfile p);
KinProfile kinProfile();
const KinModel &kinModel();  // az aktív profil modellje

namespace kin {

struct Pose {
  float x, y, z;      // mm
  float rx, ry, rz;   // fok, R = Rz(rz) * Ry(ry) * Rx(rx)
};

// q: a 6 ízületi szög fokban. pts (nem kötelező): a kinModel().draw pontjai a q szerinti helyzetben.
void forward(const float q[6], Pose &out, float pts[KIN_DRAW_POINTS][3] = nullptr);

// Merev test helyzete: R sorfolytonos 3x3 forgatás, p mm-ben.
struct Frame {
  float R[9];
  float p[3];
};

Frame poseToFrame(const Pose &p);
Pose frameToPose(const Frame &f);
void forwardFrame(const float q[6], Frame &out);

// Forgatás-segédek (sorfolytonos 3x3). rotLog: forgatásvektor radiánban (irány = tengely, hossz = szög).
void rotMul(const float a[9], const float b[9], float out[9]);
void rotTranspose(const float a[9], float out[9]);
void rotLog(const float R[9], float w[3]);
void rotExp(const float w[3], float R[9]);

// s = 0..1: a helyzet lineárisan, az állás a legrövidebb forgatás mentén (slerp).
Frame interpolate(const Frame &a, const Frame &b, float s);

// Numerikus inverz kinematika (csillapított legkisebb négyzetek). A csukló nem gömbcsukló,
// ezért nincs zárt alak. qStart a kiinduló tipp (jó tipp = gyors, folytonos megoldás).
// minDeg/maxDeg nullptr is lehet (nincs határ). A határokat a megoldás betartja.
// true: a hiba < 0,02 mm és < 0,02 fok. Ha false, q a legjobb talált érték.
bool inverse(const Frame &target, const float qStart[6], const float minDeg[6], const float maxDeg[6],
             float q[6], float *errMm = nullptr, float *errDeg = nullptr, int maxIter = 60);
bool inverse(const Pose &target, const float qStart[6], const float minDeg[6], const float maxDeg[6],
             float q[6], float *errMm = nullptr, float *errDeg = nullptr, int maxIter = 60);

}  // namespace kin
