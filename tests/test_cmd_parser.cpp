#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "cmd_parser.h"

static bool parse(const char *l, Command &c, const char *&err) { return parseCommand(l, 6, c, err); }

int main() {
  {
    Command c; const char *e = nullptr;
    assert(parseCommand("jogv 2 1 15", 6, c, e) && c.cmd == Cmd::JOGV && c.joint == 1 && c.flag == 1 && c.speed == 15.0f);
    assert(parseCommand("jogv 6 -1", 6, c, e) && c.joint == 5 && c.flag == -1 && c.speed == 0);
    assert(parseCommand("jogv 1 0", 6, c, e) && c.flag == 0);
    assert(!parseCommand("jogv 7 1", 6, c, e) && !parseCommand("jogv 0 1", 6, c, e) && !parseCommand("jogv 1 2", 6, c, e) && !parseCommand("jogv 1", 6, c, e));
    assert(!parseCommand("jogv 1 1 0", 6, c, e) && !parseCommand("jogv 1 1 501", 6, c, e) && !parseCommand("jogv 1.5 1", 6, c, e));
    assert(parseCommand("jogvl rx -1 30", 6, c, e) && c.cmd == Cmd::JOGVL && c.joint == 3 && c.flag == -1 && c.speed == 30.0f);
    assert(parseCommand("jogvl z 0", 6, c, e) && c.joint == 2 && c.flag == 0);
    assert(!parseCommand("jogvl q 1", 6, c, e) && !parseCommand("jogvl x 1 2 3", 6, c, e));
  }
  { Command c; const char *e = nullptr; assert(parseCommand("smooth 1", 6, c, e) && c.cmd == Cmd::SMOOTH && c.flag == 1); assert(parseCommand("smooth 0", 6, c, e) && c.flag == 0); assert(!parseCommand("smooth", 6, c, e)); assert(!parseCommand("smooth 2", 6, c, e)); }
  Command c;
  const char *err = "";

  assert(parse("ping", c, err) && c.cmd == Cmd::PING);
  assert(parse("  PING \r\n", c, err) && c.cmd == Cmd::PING);
  assert(parse("estop", c, err) && c.cmd == Cmd::ESTOP);
  assert(parse("arm 1", c, err) && c.cmd == Cmd::ARM && c.flag == 1);
  assert(parse("arm 0", c, err) && c.flag == 0);
  assert(!parse("arm 2", c, err));
  assert(!parse("arm", c, err));

  assert(parse("stop all", c, err) && c.cmd == Cmd::STOP && c.joint == -1);
  assert(parse("stop 3", c, err) && c.joint == 2);
  assert(!parse("stop 7", c, err));
  assert(!parse("stop 0", c, err));

  assert(parse("en all 0", c, err) && c.cmd == Cmd::ENABLE && c.joint == -1 && c.flag == 0);
  assert(parse("en 2 1", c, err) && c.joint == 1 && c.flag == 1);

  assert(parse("zero 1", c, err) && c.cmd == Cmd::ZERO && c.joint == 0);
  assert(!parse("zero all", c, err));

  assert(parse("move 2 -12.5", c, err) && c.cmd == Cmd::MOVE && c.joint == 1 && fabsf(c.value + 12.5f) < 1e-6f &&
         c.speed == 0);
  assert(parse("move 1 30 45", c, err) && fabsf(c.speed - 45.0f) < 1e-6f);
  assert(parse("jog 6 5", c, err) && c.cmd == Cmd::JOG && c.joint == 5);
  assert(!parse("move 1 abc", c, err));
  assert(!parse("move 1 10 0", c, err));      // 0 fok/s nem érvényes
  assert(!parse("move 1 10 400", c, err));    // túl gyors
  assert(!parse("move 1 nan", c, err));
  assert(!parse("move 1 1e9", c, err));

  assert(parse("learn 4 1", c, err) && c.cmd == Cmd::LEARN && c.joint == 3 && c.flag == 1);

  assert(parse("cfg? ", c, err) && c.cmd == Cmd::CFG_GET);
  assert(parse("cfg 2 26 1 -60 60.5 130 50", c, err) && c.cmd == Cmd::CFG_SET && c.cfg.id == 2 &&
         c.cfg.gearRatio == 26.0f && c.cfg.invert && c.cfg.minDeg == -60.0f && c.cfg.maxDeg == 60.5f &&
         c.cfg.maxRpm == 130 && c.cfg.acc == 50);
  assert(!parse("cfg 2 26 1 60 -60 130 50", c, err));   // min >= max
  assert(!parse("cfg 2 0 1 -60 60 130 50", c, err));    // áttétel 0
  assert(!parse("cfg 2 26 1 -60 60 0 50", c, err));     // rpm 0
  assert(!parse("cfg 2 26 1 -60 60 130 300", c, err));  // acc > 255
  assert(!parse("cfg 2 26 1 -60 60 130", c, err));      // kevés argumentum

  assert(parse("wifi Otthon Net|titkos1234", c, err) && c.cmd == Cmd::WIFI_SET && !strcmp(c.ssid, "Otthon Net") &&
         !strcmp(c.pass, "titkos1234"));
  assert(parse("wifi Nyilt", c, err) && !strcmp(c.ssid, "Nyilt") && c.pass[0] == 0);
  assert(!parse("wifi Otthon|rovid", c, err));          // WPA2: min. 8 karakter
  assert(!parse("wifi |titkos1234", c, err));           // üres SSID
  assert(parse("wifi?", c, err) && c.cmd == Cmd::WIFI_GET);

  // v0.4 parancsok
  assert(parse("mode virtual", c, err) && c.cmd == Cmd::MODE && c.flag == 1);
  assert(parse("MODE Physical", c, err) && c.flag == 0);
  assert(!parse("mode auto", c, err));
  assert(parse("sync", c, err) && c.cmd == Cmd::SYNC);
  assert(parse("ref", c, err) && c.cmd == Cmd::REF);
  assert(parse("REF \r\n", c, err) && c.cmd == Cmd::REF);
  assert(parse("home", c, err) && c.cmd == Cmd::HOME && c.speed == 0);
  assert(parse("home 30", c, err) && c.speed == 30.0f);
  assert(!parse("home 0", c, err));
  assert(parse("movej 1 2 3 4 5 -6", c, err) && c.cmd == Cmd::MOVEJ && c.angles[0] == 1 && c.angles[5] == -6 && c.speed == 0);
  assert(parse("movej 1.5 2 3 4 5 6 45", c, err) && c.speed == 45.0f && c.angles[0] == 1.5f);
  assert(!parse("movej 1 2 3", c, err));
  assert(!parse("movej 1 2 3 4 5 x", c, err));
  assert(!parse("movej 1 2 3 4 5 6 7 8", c, err));

  // movel / jogl
  assert(parse("movel 100 -200.5 300 -90 0 45", c, err) && c.cmd == Cmd::MOVEL && c.angles[1] == -200.5f && c.angles[5] == 45.0f && c.speed == 0);
  assert(parse("movel 1 2 3 4 5 6 25", c, err) && c.speed == 25.0f);
  assert(!parse("movel 1 2 3 4 5", c, err));
  assert(!parse("movel 1 2 3 4 5 x", c, err));
  assert(!parse("movel 1 2 3 4 5 6 0", c, err));
  assert(!parse("movel 1 2 3 4 5 6 900", c, err));
  assert(parse("jogl x 5", c, err) && c.cmd == Cmd::JOGL && c.joint == 0 && c.value == 5.0f && c.speed == 0);
  assert(parse("jogl RZ -10 40", c, err) && c.joint == 5 && c.value == -10.0f && c.speed == 40.0f);
  assert(parse("jogl z 1", c, err) && c.joint == 2);
  assert(!parse("jogl w 5", c, err));
  assert(!parse("jogl x", c, err));
  assert(!parse("jogl x 600", c, err));
  assert(parse("seq run Pick and Place", c, err) && c.cmd == Cmd::SEQ_RUN && c.flag == 0 && !strcmp(c.name, "Pick and Place"));
  assert(parse("seq loop Teszt", c, err) && c.flag == 1 && !strcmp(c.name, "Teszt"));
  assert(parse("seq stop", c, err) && c.cmd == Cmd::SEQ_STOP);
  assert(!parse("seq run", c, err));
  assert(!parse("seq run ", c, err));
  assert(!parse("seq", c, err));

  assert(!parse("", c, err));
  assert(!parse("   ", c, err));
  assert(!parse("repul", c, err));

  char longLine[300];
  memset(longLine, 'a', sizeof longLine);
  longLine[299] = 0;
  assert(!parse(longLine, c, err));

  // gripper
  assert(parse("grip 40", c, err) && c.cmd == Cmd::GRIP && c.flag == 0 && fabsf(c.value - 40) < 1e-6f && c.speed == 0 && c.angles[0] == 0);
  assert(parse("grip open", c, err) && c.value == 100 && parse("grip close", c, err) && c.value == 0);
  assert(parse("grip 10 60 500", c, err) && c.speed == 60 && c.angles[0] == 500);
  assert(parse("grip release", c, err) && c.flag == 1 && parse("grip stop", c, err) && c.flag == 2);
  assert(!parse("grip 101", c, err) && !parse("grip -1", c, err) && !parse("grip", c, err));
  assert(!parse("grip 10 0", c, err) && !parse("grip 10 300", c, err) && !parse("grip 10 50 0", c, err));
  assert(!parse("grip release 5", c, err));
  assert(parse("gripcfg 1950 1050", c, err) && c.cmd == Cmd::GRIPCFG && c.angles[0] == 1950 && c.angles[1] == 1050);
  assert(!parse("gripcfg 300 1000", c, err) && !parse("gripcfg 1000", c, err));

  std::puts("OK");
}
