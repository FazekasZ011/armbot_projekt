#pragma once

// Jerk-korlátos (S-görbe) sebességprofil egy 0..L úthosszra: a gyorsulás nem ugrik, hanem lineárisan nő és csökken,
// ezért a mozgás kímélőbben indul és áll meg, mint a trapéz profil.
// Fázisok: gyorsulás növekedés, állandó gyorsulás, gyorsulás csökkenés, állandó sebesség, majd ugyanez tükrözve fékezéssel.
class SCurve {
 public:
  // L: út (tetszőleges egység), vmax: legnagyobb sebesség, amax: legnagyobb gyorsulás, jmax: legnagyobb jerk
  void begin(float L, float vmax, float amax, float jmax);
  float duration() const { return total_; }
  float pos(float t) const;  // 0..L, monoton
  float vel(float t) const;  // sebesség
  float peakVelocity() const { return vpk_; }

 private:
  float accPos(float t, float *v) const;  // a gyorsító szakasz útja és sebessége (0 <= t <= tacc_)
  float L_ = 0, j_ = 1, a_ = 1, vpk_ = 0, tj_ = 0, tc_ = 0, tacc_ = 0, tv_ = 0, sacc_ = 0, total_ = 0;
};
