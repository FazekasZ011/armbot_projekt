#include "gripper_ctl.h"
#include <math.h>

using namespace grip;

void GripperCtl::sync() {
  st_.pos = static_cast<uint8_t>(pos_ + 0.5f);
  st_.target = static_cast<uint8_t>(tgt_ + 0.5f);
  if (fabsf(tgt_ - pos_) > 0.01f && !(st_.flags & (F_RELEASED | F_FAULT))) st_.flags |= F_MOVING;
  else st_.flags &= ~F_MOVING;
}

void GripperCtl::move(uint8_t pos, uint8_t speed, uint16_t limitMa, uint32_t now) {
  if (pos > 100) return;
  if (st_.flags & F_RELEASED) {
    // első parancs / elengedés után: a tervezett pozíció a cél, a servo onnan indul (nincs visszajelzés)
    started_ = false;
  }
  tgt_ = pos;
  speed_ = speed ? speed : p_.defaultSpeed;
  limit_ = limitMa ? limitMa : p_.defaultLimitMa;
  st_.flags &= ~(F_OBJECT | F_FAULT | F_RELEASED);
  overSince_ = hardSince_ = 0;
  startedAt_ = now;
  last_ = now;
  started_ = true;
  sync();
}

void GripperCtl::stop() {
  tgt_ = pos_;
  sync();
}

void GripperCtl::release() {
  tgt_ = pos_;
  st_.flags |= F_RELEASED;
  st_.flags &= ~F_MOVING;
  sync();
}

void GripperCtl::update(uint32_t now, uint16_t mA, bool sensorOk) {
  st_.mA = mA;
  if (sensorOk) st_.flags &= ~F_NOSENSOR;
  else st_.flags |= F_NOSENSOR;
  if (st_.flags & F_RELEASED) {
    last_ = now;
    sync();
    return;
  }
  const float dt = (now - last_) / 1000.0f;
  last_ = now;

  // kemény korlát: túláram -> elengedés
  if (sensorOk && mA > p_.hardLimitMa) {
    if (!hardSince_) hardSince_ = now ? now : 1;
    if (now - hardSince_ >= p_.faultMs) {
      st_.flags |= F_FAULT | F_RELEASED;
      st_.flags &= ~F_MOVING;
      tgt_ = pos_;
      sync();
      return;
    }
  } else {
    hardSince_ = 0;
  }

  const bool closing = tgt_ < pos_ - 0.01f;
  if (fabsf(tgt_ - pos_) > 0.01f) {
    const float step = speed_ * dt;
    if (tgt_ > pos_) pos_ = fminf(tgt_, pos_ + step);
    else pos_ = fmaxf(tgt_, pos_ - step);
  }

  // tárgy-érzékelés: csak zárás közben, az indítási áramlökés után
  if (sensorOk && closing && now - startedAt_ >= p_.inrushMs && mA > limit_) {
    if (!overSince_) overSince_ = now ? now : 1;
    if (now - overSince_ >= p_.detectMs) {
      tgt_ = pos_;
      st_.flags |= F_OBJECT;
      overSince_ = 0;
    }
  } else if (!closing || mA <= limit_) {
    overSince_ = 0;
  }
  sync();
}

uint16_t GripperCtl::servoUs() const {
  if (st_.flags & F_RELEASED) return 0;
  const float f = pos_ / 100.0f;
  return static_cast<uint16_t>(p_.usClose + (static_cast<float>(p_.usOpen) - p_.usClose) * f + 0.5f);
}
