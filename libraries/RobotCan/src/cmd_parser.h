#pragma once
#include <stddef.h>
#include <stdint.h>
#include "axis.h"

// Szöveges parancsok (soros port, WebSocket, később ROS-híd). Ízületek számozása 1-től.
enum class Cmd : uint8_t {
  PING, ARM, ESTOP, STOP, ENABLE, ZERO, MOVE, JOG, LEARN, CFG_GET, CFG_SET, WIFI_SET, WIFI_GET, REBOOT, HELP,
  MODE, MOVEJ, HOME, SYNC, SEQ_RUN, SEQ_STOP, REF, MOVEL, JOGL, GRIP, GRIPCFG, SMOOTH, JOGV, JOGVL
};

constexpr size_t MAX_JOINTS = 8;

struct Command {
  Cmd cmd;
  int8_t joint;   // 0 alapú index, -1 = mind; jogl: a tengely (0=x 1=y 2=z 3=rx 4=ry 5=rz)
  int flag;       // jogv / jogvl: irány (-1, 0 = megáll, 1); grip: 0 mozgás, 1 elengedés, 2 megállítás; arm / enable / learn: 0 vagy 1; mode: 1 = virtual; seq: 1 = végtelen ismétlés
  float value;    // move: cél fok; jog: elmozdulás fok; jogl: elmozdulás mm vagy fok
  float speed;    // fok/s az ízületen (movel/jogl: mm/s a TCP-n), 0 = alapértelmezett
  AxisConfig cfg; // cfg beállításhoz
  char ssid[33];
  char pass[65];
  float angles[MAX_JOINTS];  // grip: angles[0] = áramkorlát mA; gripcfg: nyitott / zárt µs; movej: cél szögek; movel: x y z rx ry rz (mm, fok)
  char name[33];             // seq run/loop: szekvencia neve
};

// true: out kitöltve. false: err rövid hibaüzenet (statikus szöveg).
bool parseCommand(const char *line, size_t numAxes, Command &out, const char *&err);
