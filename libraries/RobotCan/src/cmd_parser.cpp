#include "cmd_parser.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

namespace {

int split(char *s, char **argv, int maxn) {
  int n = 0;
  while (*s && n < maxn) {
    while (*s == ' ' || *s == '\t') s++;
    if (!*s) break;
    argv[n++] = s;
    while (*s && *s != ' ' && *s != '\t') s++;
    if (*s) *s++ = 0;
  }
  return n;
}

bool eq(const char *a, const char *b) { return strcasecmp(a, b) == 0; }

bool toF(const char *s, float &v) {
  char *e;
  const double d = strtod(s, &e);
  if (e == s || *e) return false;
  if (!(d > -1e6 && d < 1e6)) return false;
  v = static_cast<float>(d);
  return true;
}

bool toI(const char *s, int &v) {
  char *e;
  const long l = strtol(s, &e, 10);
  if (e == s || *e) return false;
  v = static_cast<int>(l);
  return true;
}

bool toFlag(const char *s, int &v) {
  if (!strcmp(s, "0")) v = 0;
  else if (!strcmp(s, "1")) v = 1;
  else return false;
  return true;
}

bool toJoint(const char *s, size_t n, bool allowAll, int8_t &j) {
  if (allowAll && eq(s, "all")) { j = -1; return true; }
  int v;
  if (!toI(s, v) || v < 1 || v > static_cast<int>(n)) return false;
  j = static_cast<int8_t>(v - 1);
  return true;
}

}  // namespace

bool parseCommand(const char *line, size_t numAxes, Command &out, const char *&err) {
  out = Command{};
  char buf[128];
  size_t len = strlen(line);
  if (len >= sizeof buf) { err = "túl hosszú parancs"; return false; }
  memcpy(buf, line, len + 1);
  while (len && (buf[len - 1] == '\r' || buf[len - 1] == '\n' || buf[len - 1] == ' ')) buf[--len] = 0;
  char *p = buf;
  while (*p == ' ' || *p == '\t') p++;
  if (!*p) { err = "üres parancs"; return false; }

  // wifi <ssid>|<jelszo>: az SSID szóközt is tartalmazhat
  if (strncasecmp(p, "wifi ", 5) == 0) {
    char *rest = p + 5;
    while (*rest == ' ') rest++;
    char *bar = strchr(rest, '|');
    const char *pass = "";
    if (bar) { *bar = 0; pass = bar + 1; }
    const size_t sl = strlen(rest), pl = strlen(pass);
    if (sl == 0 || sl > 32) { err = "az SSID 1-32 karakter"; return false; }
    if (pl != 0 && (pl < 8 || pl > 63)) { err = "a WPA2 jelszó 8-63 karakter (vagy üres)"; return false; }
    out.cmd = Cmd::WIFI_SET;
    memcpy(out.ssid, rest, sl + 1);
    memcpy(out.pass, pass, pl + 1);
    return true;
  }

  // seq run|loop <név>: a név szóközt is tartalmazhat
  if (strncasecmp(p, "seq ", 4) == 0) {
    char *rest = p + 4;
    while (*rest == ' ') rest++;
    if (strcasecmp(rest, "stop") == 0) { out.cmd = Cmd::SEQ_STOP; return true; }
    bool loop;
    if (strncasecmp(rest, "run ", 4) == 0) loop = false;
    else if (strncasecmp(rest, "loop ", 5) == 0) loop = true;
    else { err = "seq run|loop <név> | seq stop"; return false; }
    rest += loop ? 5 : 4;
    while (*rest == ' ') rest++;
    const size_t nl = strlen(rest);
    if (nl == 0 || nl > 32) { err = "a szekvencia neve 1-32 karakter"; return false; }
    out.cmd = Cmd::SEQ_RUN;
    out.flag = loop ? 1 : 0;
    memcpy(out.name, rest, nl + 1);
    return true;
  }

  char *argv[14];
  const int argc = split(p, argv, 14);
  const char *c = argv[0];

  if (eq(c, "ping")) { out.cmd = Cmd::PING; return true; }
  if (eq(c, "estop")) { out.cmd = Cmd::ESTOP; return true; }
  if (eq(c, "cfg?")) { out.cmd = Cmd::CFG_GET; return true; }
  if (eq(c, "wifi?")) { out.cmd = Cmd::WIFI_GET; return true; }
  if (eq(c, "reboot")) { out.cmd = Cmd::REBOOT; return true; }
  if (eq(c, "help")) { out.cmd = Cmd::HELP; return true; }

  if (eq(c, "sync")) { out.cmd = Cmd::SYNC; return true; }
  if (eq(c, "ref")) { out.cmd = Cmd::REF; return true; }
  if (eq(c, "mode")) {
    if (argc != 2 || (!eq(argv[1], "virtual") && !eq(argv[1], "physical"))) { err = "mode virtual|physical"; return false; }
    out.cmd = Cmd::MODE;
    out.flag = eq(argv[1], "virtual") ? 1 : 0;
    return true;
  }
  if (eq(c, "home")) {
    if (argc > 2 || (argc == 2 && (!toF(argv[1], out.speed) || out.speed <= 0 || out.speed > 360))) {
      err = "home [fok/s]";
      return false;
    }
    out.cmd = Cmd::HOME;
    return true;
  }
  if (eq(c, "movej")) {
    if (numAxes > MAX_JOINTS || (argc != static_cast<int>(numAxes) + 1 && argc != static_cast<int>(numAxes) + 2)) {
      err = "movej <szög>*N [fok/s]";
      return false;
    }
    for (size_t i = 0; i < numAxes; i++)
      if (!toF(argv[1 + i], out.angles[i])) { err = "érvénytelen szög"; return false; }
    if (argc == static_cast<int>(numAxes) + 2 && (!toF(argv[numAxes + 1], out.speed) || out.speed <= 0 || out.speed > 360)) {
      err = "a sebesség 0-360 °/s";
      return false;
    }
    out.cmd = Cmd::MOVEJ;
    return true;
  }
  if (eq(c, "movel")) {
    if (argc != 7 && argc != 8) { err = "movel x y z rx ry rz [mm/s]"; return false; }
    for (int i = 0; i < 6; i++)
      if (!toF(argv[1 + i], out.angles[i])) { err = "érvénytelen érték"; return false; }
    if (argc == 8 && (!toF(argv[7], out.speed) || out.speed <= 0 || out.speed > 500)) {
      err = "a sebesség 0-500 mm/s";
      return false;
    }
    out.cmd = Cmd::MOVEL;
    return true;
  }
  if (eq(c, "jogl")) {
    static const char *const AX[6] = {"x", "y", "z", "rx", "ry", "rz"};
    int ax = -1;
    if (argc >= 2)
      for (int i = 0; i < 6; i++)
        if (eq(argv[1], AX[i])) ax = i;
    if ((argc != 3 && argc != 4) || ax < 0 || !toF(argv[2], out.value)) {
      err = "jogl <x|y|z|rx|ry|rz> <mm|fok> [mm/s]";
      return false;
    }
    if (out.value > 500 || out.value < -500) { err = "a lépés legfeljebb 500"; return false; }
    if (argc == 4 && (!toF(argv[3], out.speed) || out.speed <= 0 || out.speed > 500)) {
      err = "a sebesség 0-500 mm/s";
      return false;
    }
    out.joint = static_cast<int8_t>(ax);
    out.cmd = Cmd::JOGL;
    return true;
  }
  if (eq(c, "grip")) {
    if (argc < 2 || argc > 4) { err = "grip <0-100|open|close> [%/s] [mA] | grip stop | grip release"; return false; }
    if (eq(argv[1], "release")) { if (argc != 2) { err = "grip release"; return false; } out.flag = 1; out.cmd = Cmd::GRIP; return true; }
    if (eq(argv[1], "stop")) { if (argc != 2) { err = "grip stop"; return false; } out.flag = 2; out.cmd = Cmd::GRIP; return true; }
    if (eq(argv[1], "open")) out.value = 100;
    else if (eq(argv[1], "close")) out.value = 0;
    else if (!toF(argv[1], out.value) || out.value < 0 || out.value > 100) { err = "a nyitás 0 (zárt) .. 100 (nyitott)"; return false; }
    if (argc >= 3 && (!toF(argv[2], out.speed) || out.speed < 1 || out.speed > 255)) { err = "a sebesség 1-255 %/s"; return false; }
    if (argc == 4 && (!toF(argv[3], out.angles[0]) || out.angles[0] < 1 || out.angles[0] > 3000)) { err = "az áramkorlát 1-3000 mA"; return false; }
    out.cmd = Cmd::GRIP;
    return true;
  }
  if (eq(c, "gripcfg")) {
    if (argc != 3 || !toF(argv[1], out.angles[0]) || !toF(argv[2], out.angles[1]) || out.angles[0] < 500 ||
        out.angles[0] > 2500 || out.angles[1] < 500 || out.angles[1] > 2500) {
      err = "gripcfg <µs nyitott> <µs zárt> (500-2500)";
      return false;
    }
    out.cmd = Cmd::GRIPCFG;
    return true;
  }
  if (eq(c, "jogv") || eq(c, "jogvl")) {  // folyamatos mozgatás: 100 ms-onként újra kell küldeni, különben ~0,3 s után lassan megáll
    const bool cart = eq(c, "jogvl");
    int ax = -1;
    if (argc >= 2) {
      if (cart) {
        static const char *const AX[6] = {"x", "y", "z", "rx", "ry", "rz"};
        for (int i = 0; i < 6; i++)
          if (eq(argv[1], AX[i])) ax = i;
      } else {
        float jf;
        if (toF(argv[1], jf) && jf >= 1 && jf <= static_cast<float>(numAxes) && jf == static_cast<float>(static_cast<int>(jf)))
          ax = static_cast<int>(jf) - 1;
      }
    }
    float dir;
    if ((argc != 3 && argc != 4) || ax < 0 || !toF(argv[2], dir) || !(dir == -1.0f || dir == 0.0f || dir == 1.0f)) {
      err = cart ? "jogvl <x|y|z|rx|ry|rz> <-1|0|1> [mm/s]" : "jogv <ízület> <-1|0|1> [fok/s]";
      return false;
    }
    if (argc == 4 && (!toF(argv[3], out.speed) || out.speed <= 0 || out.speed > 500)) {
      err = "a sebesség 0-500";
      return false;
    }
    out.joint = static_cast<int8_t>(ax);
    out.flag = static_cast<int>(dir);
    out.cmd = cart ? Cmd::JOGVL : Cmd::JOGV;
    return true;
  }
  if (eq(c, "smooth")) {
    if (argc != 2 || !toFlag(argv[1], out.flag)) { err = "smooth 0|1"; return false; }
    out.cmd = Cmd::SMOOTH;
    return true;
  }
  if (eq(c, "arm")) {
    if (argc != 2 || !toFlag(argv[1], out.flag)) { err = "arm 0|1"; return false; }
    out.cmd = Cmd::ARM;
    return true;
  }
  if (eq(c, "stop")) {
    if (argc != 2 || !toJoint(argv[1], numAxes, true, out.joint)) { err = "stop <1-N|all>"; return false; }
    out.cmd = Cmd::STOP;
    return true;
  }
  if (eq(c, "en")) {
    if (argc != 3 || !toJoint(argv[1], numAxes, true, out.joint) || !toFlag(argv[2], out.flag)) {
      err = "en <1-N|all> <0|1>";
      return false;
    }
    out.cmd = Cmd::ENABLE;
    return true;
  }
  if (eq(c, "zero")) {
    if (argc != 2 || !toJoint(argv[1], numAxes, false, out.joint)) { err = "zero <1-N>"; return false; }
    out.cmd = Cmd::ZERO;
    return true;
  }
  if (eq(c, "move") || eq(c, "jog")) {
    const bool isMove = eq(c, "move");
    if ((argc != 3 && argc != 4) || !toJoint(argv[1], numAxes, false, out.joint) || !toF(argv[2], out.value)) {
      err = isMove ? "move <1-N> <fok> [fok/s]" : "jog <1-N> <fok> [fok/s]";
      return false;
    }
    if (argc == 4 && (!toF(argv[3], out.speed) || out.speed <= 0 || out.speed > 360)) {
      err = "a sebesség 0-360 °/s";
      return false;
    }
    out.cmd = isMove ? Cmd::MOVE : Cmd::JOG;
    return true;
  }
  if (eq(c, "learn")) {
    if (argc != 3 || !toJoint(argv[1], numAxes, false, out.joint) || !toFlag(argv[2], out.flag)) {
      err = "learn <1-N> <0|1>";
      return false;
    }
    out.cmd = Cmd::LEARN;
    return true;
  }
  if (eq(c, "cfg")) {
    int inv, rpm, acc;
    float gear, mn, mx;
    if (argc != 8 || !toJoint(argv[1], numAxes, false, out.joint) || !toF(argv[2], gear) ||
        !toFlag(argv[3], inv) || !toF(argv[4], mn) || !toF(argv[5], mx) || !toI(argv[6], rpm) ||
        !toI(argv[7], acc)) {
      err = "cfg <1-N> <áttétel> <inv 0|1> <min> <max> <maxrpm> <acc>";
      return false;
    }
    if (gear < 0.1f || gear > 1000.0f) { err = "az áttétel 0,1-1000"; return false; }
    if (mn >= mx || mn < -3000 || mx > 3000) { err = "érvénytelen határok"; return false; }
    if (rpm < 1 || rpm > 3000) { err = "maxrpm 1-3000"; return false; }
    if (acc < 0 || acc > 255) { err = "acc 0-255"; return false; }
    out.cmd = Cmd::CFG_SET;
    out.cfg = AxisConfig{static_cast<uint8_t>(out.joint + 1), gear, inv == 1, mn, mx,
                         static_cast<uint16_t>(rpm), static_cast<uint8_t>(acc)};
    return true;
  }
  err = "ismeretlen parancs (help)";
  return false;
}
