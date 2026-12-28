#pragma once
#include <stdint.h>
#include "mks_protocol.h"

// Gripper CAN protokoll (ID 10). A keret az MKS-szel azonos felépítésű: [kód][adat...][CRC],
// CRC = (ID + kód + adatok) & 0xFF. Minden kérésre (broadcast kivételével) az állapotkeret (0x11) a válasz.
namespace grip {

constexpr uint8_t ID = 10;

enum Code : uint8_t {
  MOVE    = 0x10,  // pos(1: 0 zárt .. 100 nyitott) speed(1: %/s, 0 = alap) limit(2: mA, 0 = alap)
  STATUS  = 0x11,  // kérés: nincs adat; válasz: pos(1) target(1) mA(2) flags(1)
  SETUP   = 0x12,  // usOpen(2) usClose(2): servo-impulzus a nyitott / zárt végálláshoz, mentve a csomóponton
  RELEASE = 0x13,  // a servo elengedése (nincs tartás)
  STOP    = 0xF7,  // megáll és tart (ugyanaz a kód, mint az MKS vészstopnál; broadcastra is)
};

enum Flags : uint8_t {
  F_MOVING   = 1,   // a cél még nincs elérve
  F_OBJECT   = 2,   // zárás közben áramkorlát miatt megállt: tárgy van a markolóban
  F_FAULT    = 4,   // túláram: a servo el lett engedve
  F_RELEASED = 8,   // a servo nincs tartva
  F_NOSENSOR = 16,  // az INA219 nem válaszol (az áramkorlát nem működik)
};

struct Status {
  uint8_t pos = 100;      // jelenlegi (tervezett) nyitás, %
  uint8_t target = 100;   // cél, %
  uint16_t mA = 0;        // mért áram
  uint8_t flags = F_RELEASED;
  bool moving() const { return flags & F_MOVING; }
  bool object() const { return flags & F_OBJECT; }
  bool fault() const { return flags & F_FAULT; }
  bool released() const { return flags & F_RELEASED; }
};

mks::Frame makeMove(uint8_t pos, uint8_t speedPctPerS, uint16_t limitMa);
mks::Frame makeStatusReq();
mks::Frame makeSetup(uint16_t usOpen, uint16_t usClose);
mks::Frame makeRelease();
mks::Frame makeStop(uint16_t id = ID);
mks::Frame makeStatusReply(const Status &s);

// Tartomány: pos <= 100, usOpen/usClose 500..2500 µs. Hibás adatnál len = 0 (mint az MKS-nél).
bool parseStatus(const mks::Frame &f, Status &s);

// A kérés értelmezése a csomópont oldalán. false: nem a gripperé / hibás CRC / ismeretlen kód.
struct Request {
  Code code;
  uint8_t pos, speed;
  uint16_t limitMa, usOpen, usClose;
};
bool parseRequest(const mks::Frame &f, Request &r);

}  // namespace grip
