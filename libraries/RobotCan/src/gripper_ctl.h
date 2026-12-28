#pragma once
#include <stdint.h>
#include "gripper_protocol.h"

// A gripper csomópont vezérlő logikája, hardverfüggetlenül (PC-n tesztelhető).
// 0 = zárt, 100 = nyitott. A servónak nincs visszajelzése: a pozíció a kiadott (tervezett) érték.
// Zárás közben, ha az áram a korláton túl marad, a markoló megáll és tartja: tárgy-érzékelés.
struct GripperParams {
  uint16_t usOpen = 1900;       // servo-impulzus nyitott végálláshoz (µs); a beállítás SETUP-pal felülírható
  uint16_t usClose = 1100;      // zárt végálláshoz
  float defaultSpeed = 80.0f;   // %/s, ha a kérés 0
  uint16_t defaultLimitMa = 450;  // tárgy-érzékelés áramkorlátja, ha a kérés 0
  uint16_t hardLimitMa = 900;   // ezen felül túláram: a servo elengedése
  uint32_t inrushMs = 200;      // mozgás elején ennyi ideig nem érzékelünk (indítási áramlökés)
  uint32_t detectMs = 120;      // ennyi ideig kell az áramkorlát felett maradnia
  uint32_t faultMs = 300;       // a kemény korlát felett ennyi ideig = hiba
};

class GripperCtl {
 public:
  void begin(const GripperParams &p) { p_ = p; st_ = grip::Status{}; pos_ = 100.0f; tgt_ = 100.0f; }
  void setup(uint16_t usOpen, uint16_t usClose) { p_.usOpen = usOpen; p_.usClose = usClose; }

  // pos: 0..100 %, speed: %/s (0 = alap), limitMa: 0 = alap. Töröl hibát és tárgyjelzést.
  void move(uint8_t pos, uint8_t speed, uint16_t limitMa, uint32_t now);
  void stop();     // megáll és tart
  void release();  // a servo elengedése
  void update(uint32_t now, uint16_t currentMa, bool sensorOk);

  // 0 = a servo nincs hajtva (nincs impulzus)
  uint16_t servoUs() const;
  grip::Status status() const { return st_; }
  const GripperParams &params() const { return p_; }

 private:
  GripperParams p_;
  grip::Status st_;
  float pos_ = 100.0f, tgt_ = 100.0f, speed_ = 80.0f;
  uint16_t limit_ = 450;
  uint32_t last_ = 0, startedAt_ = 0, overSince_ = 0, hardSince_ = 0;
  bool started_ = false;
  void sync();
};
