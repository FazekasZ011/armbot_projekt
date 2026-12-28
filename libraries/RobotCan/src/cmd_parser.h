#pragma once
#include <stddef.h>
#include <stdint.h>
#include "axis.h"

// Szöveges parancsok (soros port, WebSocket, később ROS-híd). Ízületek számozása 1-től.
enum class Cmd : uint8_t {
  PING, ARM, ESTOP, STOP, ENABLE, ZERO, MOVE, JOG, LEARN, CFG_GET, CFG_SET, WIFI_SET, WIFI_GET, REBOOT, HELP,
  MODE, MOVEJ, HOME, SYNC, SEQ_RUN, SEQ_STOP, REF
};

constexpr size_t MAX_JOINTS = 8;

struct Command {
  Cmd cmd;
  int8_t joint;   // 0 alapú index, -1 = mind
  int flag;       // arm / enable / learn: 0 vagy 1; mode: 1 = virtual; seq: 1 = végtelen ismétlés
  float value;    // move: cél fok; jog: elmozdulás fok
  float speed;    // fok/s az ízületen, 0 = alapértelmezett
  AxisConfig cfg; // cfg beállításhoz
  char ssid[33];
  char pass[65];
  float angles[MAX_JOINTS];  // movej: cél szögek
  char name[33];             // seq run/loop: szekvencia neve
};

// true: out kitöltve. false: err rövid hibaüzenet (statikus szöveg).
bool parseCommand(const char *line, size_t numAxes, Command &out, const char *&err);
