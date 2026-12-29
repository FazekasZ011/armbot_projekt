#pragma once
#include <stddef.h>
#include "kinematics.h"
#include "scurve.h"

// Szinkronizált ízületi S-görbe pálya, legfeljebb 2 egymásra rakott szakasszal (simítás a szekvenciában).
// A szakaszok elmozdulásai összeadódnak: az ív sima, a végpont pontosan a megadott cél.
class JointPath {
 public:
  static constexpr size_t N = 6;
  // from: aktuális szögek; to: cél (a kihagyott ízületek célja legyen egyenlő a mostani szöggel); T: a trapéz idő (a leghosszabb ízület / sebessége);
  // acc, jerk: a legnagyobb úton lévő ízület gyorsulása és jerkje (fok/s², fok/s³). Visszatér a szakasz időtartamával (s).
  float startNew(const float *from, const float *to, float T, float acc, float jerk);
  // Hozzáfűz egy szakaszt a pálya jelenlegi végétől; false, ha nem fut pálya vagy nincs szabad hely.
  bool chain(const float *to, float T, float acc, float jerk, float *durationOut = nullptr);
  bool canChain() const { return active_ && !(seg_[0].on && seg_[1].on); }
  bool active() const { return active_; }
  const float *end() const { return end_; }  // a teljes pálya végpontja
  // Előrelép dt-vel; q: az új parancsolt szögek. false: a pálya véget ért (q a végpont).
  bool step(float dt, float *q);

 private:
  struct Seg {
    bool on = false;
    float d[N] = {};
    SCurve s;
    float t0 = 0;
  };
  float add(Seg &g, const float *from, const float *to, float T, float acc, float jerk);
  Seg seg_[2];
  float base_[N] = {}, end_[N] = {}, t_ = 0;
  bool active_ = false;
};

// Egy tengely sebességrámpája a folyamatos mozgatáshoz: v a pillanatnyi sebesség (előjeles), des a kívánt, acc a gyorsulás.
// q-t a [mn, mx] tartományban tartja, a határ előtt fékez. Visszatér a q új értékével.
float jogAdvance(float q, float &v, float dt, float des, float acc, float mn, float mx);

// Folyamatos derékszögű mozgatás: a TCP-célt tick-enként léptetjük egy tengely mentén (0-2: mm, 3-5: fok a világ tengelye körül),
// az IK adja az ízületi szögeket. A sebesség rámpás; ha egy ízület túl gyors lenne, a TCP lassul.
class CartJog {
 public:
  enum Result { OK, IK_FAIL, SPEED_FAIL, JUMP_FAIL };
  void begin(const float *q);  // kiindulás: az aktuális szögek (a TCP-cél az előre kinematikából jön)
  // ax: 0..5, des: kívánt sebesség (mm/s vagy fok/s, előjeles), acc: gyorsulás ugyanabban az egységben,
  // jointDps: ízületenkénti sebességkorlát, jump: legnagyobb ízületi ugrás tick-enként (fok). qOut: az új parancsolt szögek.
  Result step(float dt, int ax, float des, float acc, const float *mn, const float *mx, const float *jointDps, float jump, float *qOut);
  float velocity() const { return v_; }
  const float *q() const { return q_; }
  const kin::Frame &frame() const { return f_; }

 private:
  kin::Frame f_{};
  float q_[JointPath::N] = {};
  float v_ = 0;
};
