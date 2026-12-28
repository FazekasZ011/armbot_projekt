#pragma once
#include <stddef.h>
#include <stdint.h>
#include "axis.h"
#include "kinematics.h"

struct AxisSnap {
  uint8_t id;
  bool online;
  bool enabled;
  uint8_t status;  // MKS futási állapot (0xF1)
  float deg;      // fizikai szög
  float virt;     // virtuális szög
  bool ref;       // referenciázott (a nullpont ismert, fizikai mozgás engedett)
};

struct GripSnap {
  bool online;          // a valódi gripper válaszol a buszon (Virtual módban is mérve)
  bool sim;             // Virtual mód: a pozíció és a cél szimulált
  uint8_t pos, target;  // %, 0 zárt .. 100 nyitott
  uint16_t mA;
  uint8_t flags;        // grip::Flags
};

// Mind a nullával tér vissza, ha nem fér a pufferbe; különben az írt karakterek száma.
size_t jsonEscape(char *dst, size_t cap, const char *src);
size_t buildStatusJson(char *dst, size_t cap, const AxisSnap *a, size_t n, bool armed, bool virtualMode,
                       size_t clients, int learnId, float learnMin, float learnMax, int seqStep, int seqCount,
                       const float *tcp /* x,y,z,rx,ry,rz */, const GripSnap *grip = nullptr);
size_t buildConfigJson(char *dst, size_t cap, const AxisConfig *c, size_t n);
size_t buildLogJson(char *dst, size_t cap, const char *msg);
size_t buildNetJson(char *dst, size_t cap, const char *mode, const char *ip, const char *ssid);
size_t buildKinJson(char *dst, size_t cap, const KinModel &m);
size_t buildLearnedJson(char *dst, size_t cap, int id, float mn, float mx);
