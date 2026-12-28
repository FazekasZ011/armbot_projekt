// v0.12.0 - Robotkar agy: CAN-master + WiFi/WebSocket vezérlés + soros konzol.
// Virtual mód (alap): a kar nem mozog, a felület szimulált ízületekkel dolgozik.
// Physical mód: a mozgáshoz ARM kell. Indításkor sosem mozog semmi.
#include <axis.h>
#include <cmd_parser.h>
#include <gripper_protocol.h>
#include <json_out.h>
#include <kinematics.h>
#include <linear_path.h>
#include <math.h>
#include <scurve.h>
#include <sequence.h>
#include <stdarg.h>
#include <stdlib.h>
#include <twai_bus.h>
#include "config.h"
#include "settings.h"
#include "web.h"

static TwaiBus bus;
static AxisConfig cfgs[NUM_AXES];
static WifiCfg wifiCfg;
static Axis *axes[NUM_AXES];

struct AxisState {
  bool online = false;
  bool en = false;
  uint8_t st = 0;
  float deg = 0;
  uint8_t fails = 0;
  uint32_t nextTry = 0;
};
static AxisState S[NUM_AXES];
static bool refd[NUM_AXES];  // referenciázott: a nullpont ismert (bekapcsolás után mindig hamis)

// Gripper (CAN ID 10, külön csomópont). Virtual módban helyben szimulálva.
struct GripState {
  bool online = false;
  grip::Status st;
  uint8_t fails = 0;
  uint32_t nextTry = 0;
  uint8_t lastFlags = 0;
};
static GripState G;
static float vgPos = 100, vgTgt = 100, vgSpd = 80;  // virtuális markoló: nyitás %, cél, sebesség (%/s)

static bool virt = true;  // indulás: virtuális mód
static float vdeg[NUM_AXES], vtgt[NUM_AXES], vspd[NUM_AXES];  // virtuális szög, cél, sebesség (fok/s)

static bool armed = false;
static bool armFromWs = false;
static uint32_t lastPing = 0;
static int learnJoint = -1;
static float lMin = 0, lMax = 0;
static uint32_t rebootAt = 0;
static bool otaHandled = false;

// Szekvencia-futtató
enum class SeqPhase : uint8_t { IDLE, MOVING, PAUSING };
static SeqPhase seqPhase = SeqPhase::IDLE;
static SeqStep seqSteps[SEQ_MAX_STEPS];
static int seqN = 0, seqIdx = 0;
static bool seqLoop = false;
static uint32_t seqDeadline = 0, seqPauseUntil = 0;
static bool seqGripWait = false;  // a lépés markolómozgására várunk
static uint32_t seqGripDeadline = 0;

// Lineáris (derékszögű) mozgás: a TCP egyenes pályán halad, tick-enként IK adja az ízületi célokat.
static bool linActive = false;
// Sima (S-görbe) mozgás: a kar ízületi mozgásai a brainből folyamatos célpontokkal mennek, nem az MKS saját trapéz profiljával.
static bool smoothOn = false;
static bool jpActive = false;
static float jpQ0[NUM_AXES], jpQ1[NUM_AXES], jpT = 0;
static bool jpSkip[NUM_AXES];
static uint32_t jpLast = 0;
static SCurve jpS;
static LinearPath lpath;
static kin::Frame linGoal;
static float linT = 0;  // pályaidő (s)
static float linQ[NUM_AXES];  // az utolsó kiadott ízületi cél (fok)
static uint32_t linLast = 0;

static void say(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void say(const char *fmt, ...) {
  char m[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(m, sizeof m, fmt, ap);
  va_end(ap);
  {  // a levágott üzenet ne végződjön félbevágott UTF-8 karakterrel (a böngésző elutasítaná a keretet)
    size_t l = strlen(m);
    if (l >= sizeof m - 1) {
      while (l > 0 && (static_cast<unsigned char>(m[l - 1]) & 0xC0) == 0x80) l--;
      if (l > 0 && static_cast<unsigned char>(m[l - 1]) >= 0xC0) l--;
      m[l] = 0;
    }
  }
  Serial.println(m);
  char j[300];
  if (buildLogJson(j, sizeof j, m)) webBroadcast(j);
}

static void sendConfig() {
  char b[900];
  if (buildConfigJson(b, sizeof b, cfgs, NUM_AXES)) webBroadcast(b);
}

static void sendKin() {
  char b[700];
  if (buildKinJson(b, sizeof b, kinModel())) webBroadcast(b);
}

static void sendNet() {
  char b[200];
  if (buildNetJson(b, sizeof b, webMode(), webIp(), webSsid())) webBroadcast(b);
}

static float curAngle(size_t i) { return virt ? vdeg[i] : S[i].deg; }
static float maxDps(size_t i) { return cfgs[i].maxRpm * 6.0f / cfgs[i].gearRatio; }

static void seqAbort(const char *why) {
  if (seqPhase != SeqPhase::IDLE) {
    seqPhase = SeqPhase::IDLE;
    seqGripWait = false;
    seqN = seqIdx = 0;
    say("Szekvencia leállítva: %s", why);
  }
}

static void stopAllPhysical() {
  linActive = false;
  jpActive = false;
  for (size_t i = 0; i < NUM_AXES; i++)
    if (S[i].online) axes[i]->stop();
}

static void stopAllVirtual() {
  linActive = false;
  jpActive = false;
  for (size_t i = 0; i < NUM_AXES; i++) vtgt[i] = vdeg[i];
}

static void estopAll() {
  bus.send(mks::makeFrame(0, mks::EMERGENCY_STOP));  // broadcast, nincs válasz
  stopAllVirtual();
  vgTgt = vgPos;
  armed = false;
}

// Egy ízület mozgatása az aktív módban. dps: ízületi fok/s.
static bool moveJoint(size_t j, float target, float dps) {
  if (!(target >= cfgs[j].minDeg && target <= cfgs[j].maxDeg)) {
    say("J%u: a cél (%.1f°) a határon kívül van (%.1f ... %.1f).", static_cast<unsigned>(j + 1), target,
        cfgs[j].minDeg, cfgs[j].maxDeg);
    return false;
  }
  if (dps > maxDps(j)) dps = maxDps(j);
  if (dps < 0.2f) dps = 0.2f;
  if (virt) {
    vtgt[j] = target;
    vspd[j] = dps;
    return true;
  }
  if (!armed) {
    say("A mozgás nincs engedélyezve (ARM).");
    return false;
  }
  if (!S[j].online) {
    say("J%u nem elérhető.", static_cast<unsigned>(j + 1));
    return false;
  }
  if (!refd[j]) {
    say("J%u nincs referenciázva: előbb Referencia felvétel (ref).", static_cast<unsigned>(j + 1));
    return false;
  }
  float rpm = axes[j]->rpmForDegPerSec(dps);
  if (rpm < 1.0f) rpm = 1.0f;
  if (rpm > 3000.0f) rpm = 3000.0f;
  uint8_t st = 0;
  const AxisResult r = axes[j]->moveToDeg(target, static_cast<uint16_t>(rpm + 0.5f), st);
  if (r != AxisResult::OK) {
    say("J%u mozgáshiba: %s (cél %.1f°)", static_cast<unsigned>(j + 1), toString(r), target);
    return false;
  }
  return true;
}

// Szinkronizált mozgás: minden ízület egyszerre ér célba. Visszatér az időtartammal (s), vagy -1 hibánál.
static float moveAll(const float *tgt, float dps) {
  if (!virt && !armed) {
    say("A mozgás nincs engedélyezve (ARM).");
    return -1;
  }
  if (dps <= 0) dps = DEFAULT_DPS;
  bool skip[NUM_AXES];
  for (size_t i = 0; i < NUM_AXES; i++) {
    if (!(tgt[i] >= cfgs[i].minDeg && tgt[i] <= cfgs[i].maxDeg)) {
      say("J%u: a cél (%.1f°) a határon kívül van.", static_cast<unsigned>(i + 1), tgt[i]);
      return -1;
    }
    skip[i] = !virt && !S[i].online;
    if (skip[i]) say("J%u nem elérhető, kihagyva.", static_cast<unsigned>(i + 1));
  }
  if (!virt) {
    for (size_t i = 0; i < NUM_AXES; i++)
      if (!skip[i] && !refd[i]) {
        say("J%u nincs referenciázva: előbb Referencia felvétel (ref).", static_cast<unsigned>(i + 1));
        return -1;
      }
  }
  float T = 0.05f;
  for (size_t i = 0; i < NUM_AXES; i++) {
    if (skip[i]) continue;
    const float d = fabsf(tgt[i] - curAngle(i));
    const float v = fminf(dps, maxDps(i));
    if (v > 0) T = fmaxf(T, d / v);
  }
  if (smoothOn) {  // S-görbe: a brain tick-enként küldi a köztes célpontokat
    float dmax = 0;
    for (size_t i = 0; i < NUM_AXES; i++) {
      jpSkip[i] = skip[i];
      jpQ0[i] = curAngle(i);
      jpQ1[i] = skip[i] ? jpQ0[i] : tgt[i];
      dmax = fmaxf(dmax, fabsf(jpQ1[i] - jpQ0[i]));
    }
    if (dmax < 0.05f) return T;
    jpS.begin(1.0f, 1.0f / T, JOINT_ACC / dmax, JOINT_JERK / dmax);
    jpT = 0;
    jpLast = millis();
    linActive = false;
    jpActive = true;
    return jpS.duration() + 0.1f;
  }
  for (size_t i = 0; i < NUM_AXES; i++) {
    if (skip[i]) continue;
    const float d = fabsf(tgt[i] - curAngle(i));
    if (d < 0.05f) continue;
    moveJoint(i, tgt[i], d / T);
  }
  return T;
}

static bool reached(const float *tgt) {
  for (size_t i = 0; i < NUM_AXES; i++) {
    if (!virt && !S[i].online) continue;
    if (fabsf(curAngle(i) - tgt[i]) > 0.5f) return false;
  }
  return true;
}

static void jointLimits(float *mn, float *mx) {
  for (size_t i = 0; i < NUM_AXES; i++) {
    mn[i] = cfgs[i].minDeg;
    mx[i] = cfgs[i].maxDeg;
  }
}

// Lineáris mozgás leállítása (a motorok is megállnak).
static void linHalt(const char *why) {
  if (!linActive && !jpActive) return;
  const bool wasLin = linActive;
  linActive = false;
  jpActive = false;
  if (virt) stopAllVirtual();
  else stopAllPhysical();
  say("%s mozgás leállítva: %s", wasLin ? "Lineáris" : "Sima", why);
}

static bool linReady() {
  if (!virt && !armed) {
    say("A mozgás nincs engedélyezve (ARM).");
    return false;
  }
  if (!virt) {
    for (size_t i = 0; i < NUM_AXES; i++) {
      if (!S[i].online) {
        say("Lineáris mozgáshoz mind a 6 ízületnek elérhetőnek kell lennie (J%u nem elérhető).", static_cast<unsigned>(i + 1));
        return false;
      }
      if (!refd[i]) {
        say("J%u nincs referenciázva: előbb Referencia felvétel (ref).", static_cast<unsigned>(i + 1));
        return false;
      }
    }
  }
  return true;
}

// Új egyenes pálya a jelenlegi (vagy a már futó pálya aktuális) helyzetből a célig.
// A teljes pályát indulás előtt végigszámoljuk: ha bárhol nem járható, nem indul el.
static bool linBegin(const kin::Frame &goal, float mms) {
  if (!linReady()) return false;
  if (mms <= 0) mms = LIN_DEFAULT_MMS;
  float q0[NUM_AXES], mn[NUM_AXES], mx[NUM_AXES];
  kin::Frame start;
  if (linActive) {
    start = lpath.at(linT);
    for (size_t i = 0; i < NUM_AXES; i++) q0[i] = linQ[i];
  } else {
    for (size_t i = 0; i < NUM_AXES; i++) q0[i] = curAngle(i);
    kin::forwardFrame(q0, start);
  }
  jointLimits(mn, mx);
  LinearPath np;
  np.begin(start, goal, mms, mms * LIN_DEG_PER_MM, LIN_ACCEL, smoothOn ? LIN_JERK : 0.0f);
  if (np.duration() <= 0) {
    say("A TCP már a célban van.");
    return false;
  }
  int n = static_cast<int>(np.duration() / 0.1f) + 1;
  if (n > 100) n = 100;
  const float dt = np.duration() / n;
  float q[NUM_AXES];
  for (size_t i = 0; i < NUM_AXES; i++) q[i] = q0[i];
  for (int k = 1; k <= n; k++) {
    float qn[NUM_AXES], em, ed;
    if (!kin::inverse(np.at(dt * k), q, mn, mx, qn, &em, &ed, 25)) {
      say("A pálya nem járható (%.0f%%-nál %.1f mm / %.1f° hiba): hatótávon, ízületi határon vagy szingularitáson kívül.",
          100.0f * k / n, em, ed);
      return false;
    }
    for (size_t i = 0; i < NUM_AXES; i++) {
      if (fabsf(qn[i] - q[i]) > 40.0f) {
        say("A pálya szingularitáson megy át (J%u %.0f°-ot ugrik): válassz másik utat.", static_cast<unsigned>(i + 1),
            fabsf(qn[i] - q[i]));
        return false;
      }
      q[i] = qn[i];
    }
  }
  seqAbort("linearis mozgas");
  lpath = np;
  linGoal = goal;
  linT = 0;
  linLast = millis();
  for (size_t i = 0; i < NUM_AXES; i++) linQ[i] = q0[i];
  linActive = true;
  return true;
}

static void linTick(uint32_t now) {
  if (!linActive || now - linLast < LIN_TICK_MS) return;
  if (!virt && !armed) {
    linHalt("ARM kikapcsolva");
    return;
  }
  float dt = (now - linLast) / 1000.0f;
  linLast = now;
  if (dt > 0.2f) dt = 0.2f;  // lassú ciklus után sem ugrunk
  if (!virt)
    for (size_t i = 0; i < NUM_AXES; i++)
      if (!S[i].online) {
        linHalt("ízület nem elérhető");
        return;
      }
  float mn[NUM_AXES], mx[NUM_AXES], qn[NUM_AXES], em, ed;
  jointLimits(mn, mx);
  float tNext = linT + dt;
  if (!kin::inverse(lpath.at(tNext), linQ, mn, mx, qn, &em, &ed, 12)) {
    linHalt("nem jarhato pont (IK)");
    return;
  }
  // ha valamelyik ízület túl gyors lenne, a pályaidőt lassítjuk (a geometria nem változik)
  float r = 0;
  for (size_t i = 0; i < NUM_AXES; i++) {
    const float lim = fminf(maxDps(i), LIN_MAX_JOINT_DPS);
    const float v = fabsf(qn[i] - linQ[i]) / (dt * lim);
    if (v > r) r = v;
  }
  if (r > 1.0f) {
    tNext = linT + dt / r;
    if (!kin::inverse(lpath.at(tNext), linQ, mn, mx, qn, &em, &ed, 12)) {
      linHalt("nem jarhato pont (IK)");
      return;
    }
  }
  for (size_t i = 0; i < NUM_AXES; i++) {
    if (qn[i] < mn[i]) qn[i] = mn[i];
    if (qn[i] > mx[i]) qn[i] = mx[i];
    if (fabsf(qn[i] - linQ[i]) > LIN_MAX_JUMP_DEG) {
      linHalt("szingularitas kozeleben az izulet tul nagyot ugrana");
      return;
    }
  }
  for (size_t i = 0; i < NUM_AXES; i++) {
    const float d = fabsf(qn[i] - linQ[i]);
    if (d < 0.005f) continue;
    if (!moveJoint(i, qn[i], d / dt * 1.2f + 0.5f)) {
      linHalt("mozgas hiba");
      return;
    }
  }
  for (size_t i = 0; i < NUM_AXES; i++) linQ[i] = qn[i];
  linT = tNext;
  if (lpath.done(linT)) {
    linActive = false;
    say("Lineáris mozgás kész.");
  }
}

static void jpTick(uint32_t now) {
  if (!jpActive || now - jpLast < LIN_TICK_MS) return;
  if (!virt && !armed) {
    linHalt("ARM kikapcsolva");
    return;
  }
  float dt = (now - jpLast) / 1000.0f;
  jpLast = now;
  if (dt > 0.2f) dt = 0.2f;
  if (!virt)
    for (size_t i = 0; i < NUM_AXES; i++)
      if (!jpSkip[i] && !S[i].online) {
        linHalt("ízület nem elérhető");
        return;
      }
  const float prevT = jpT;
  jpT += dt;
  const bool end = jpT >= jpS.duration();
  const float f = jpS.pos(jpT), fp = jpS.pos(prevT);
  for (size_t i = 0; i < NUM_AXES; i++) {
    if (jpSkip[i]) continue;
    const float d = jpQ1[i] - jpQ0[i];
    if (fabsf(d) < 0.005f) continue;
    const float q = jpQ0[i] + d * f, step = fabsf(d * (f - fp));
    if (!moveJoint(i, q, step / dt * 1.2f + 0.5f)) {
      linHalt("mozgás hiba");
      return;
    }
  }
  if (end) {
    jpActive = false;
    say("Sima mozgás kész.");
  }
}

static bool doGrip(const Command &c);
static bool gripBusy();

static bool seqBeginStep() {
  const SeqStep &st = seqSteps[seqIdx];
  const float T = moveAll(st.a, st.dps);
  if (T < 0) return false;
  seqDeadline = millis() + static_cast<uint32_t>(T * 1500.0f) + 2000;
  seqPhase = SeqPhase::MOVING;
  return true;
}

static void seqStart(const char *name, bool loop) {
  seqAbort("új szekvencia indul");
  if (!virt && !armed) {
    say("A mozgás nincs engedélyezve (ARM).");
    return;
  }
  char *pos = static_cast<char *>(malloc(DATA_MAX + 1));
  char *seq = static_cast<char *>(malloc(DATA_MAX + 1));
  if (!pos || !seq) {
    free(pos);
    free(seq);
    say("Nincs elég memória.");
    return;
  }
  dataRead("positions", pos, DATA_MAX + 1);
  dataRead("sequences", seq, DATA_MAX + 1);
  const char *rec;
  size_t len;
  const char *err = "";
  int n = -1;
  if (!findRecord(seq, name, rec, len)) err = "nincs ilyen szekvencia";
  else n = parseSequenceRecord(rec, len, pos, NUM_AXES, seqSteps, SEQ_MAX_STEPS, err);
  free(pos);
  free(seq);
  if (n < 0) {
    say("Szekvenciahiba (%s): %s", name, err);
    return;
  }
  seqN = n;
  seqIdx = 0;
  seqLoop = loop;
  if (!seqBeginStep()) {
    seqPhase = SeqPhase::IDLE;
    seqN = 0;
    return;
  }
  say("Szekvencia indul: %s (%d lépés%s)", name, n, loop ? ", ismetles" : "");
}

static void seqTick(uint32_t now) {
  if (seqPhase == SeqPhase::IDLE) return;
  if (!virt && !armed) {
    seqAbort("ARM kikapcsolva");
    return;
  }
  if (seqPhase == SeqPhase::MOVING) {
    if (reached(seqSteps[seqIdx].a) || now > seqDeadline) {
      seqPhase = SeqPhase::PAUSING;
      seqPauseUntil = now + seqSteps[seqIdx].pauseMs;
      if (seqSteps[seqIdx].grip >= 0) {  // a markoló a pozíció elérésekor mozdul
        Command gc{};
        gc.cmd = Cmd::GRIP;
        gc.value = seqSteps[seqIdx].grip;
        if (!doGrip(gc)) {
          seqAbort("markoló hiba");
          return;
        }
        seqGripWait = true;
        seqGripDeadline = now + 6000;
      }
    }
  } else if (seqGripWait && gripBusy() && now < seqGripDeadline) {
    return;  // a markoló még mozog: a következő lépés vár
  } else if (now >= seqPauseUntil) {
    seqGripWait = false;
    if (++seqIdx >= seqN) {
      if (!seqLoop) {
        seqPhase = SeqPhase::IDLE;
        seqN = seqIdx = 0;
        say("Szekvencia kész.");
        return;
      }
      seqIdx = 0;
    }
    if (!seqBeginStep()) seqAbort("lépéshiba");
  }
}

static void simStep(uint32_t now) {
  static uint32_t last = 0;
  if (last == 0) {
    last = now;
    return;
  }
  const float dt = (now - last) / 1000.0f;
  last = now;
  for (size_t i = 0; i < NUM_AXES; i++) {
    const float d = vtgt[i] - vdeg[i];
    const float step = vspd[i] * dt;
    if (fabsf(d) <= step) vdeg[i] = vtgt[i];
    else vdeg[i] += d > 0 ? step : -step;
  }
  const float gd = vgTgt - vgPos, gs = vgSpd * dt;
  if (fabsf(gd) <= gs) vgPos = vgTgt;
  else vgPos += gd > 0 ? gs : -gs;
}

static bool gripRequest(const mks::Frame &req, grip::Status &out) {
  if (req.len == 0) return false;
  bus.flush();
  if (!bus.send(req)) return false;
  const uint32_t t0 = millis();
  while (millis() - t0 < 30) {
    mks::Frame f;
    if (!bus.receive(f, 5)) continue;
    if (grip::parseStatus(f, out)) return true;
  }
  return false;
}

static void gripNotify(uint8_t flags) {
  const uint8_t ch = flags ^ G.lastFlags;
  if ((ch & grip::F_OBJECT) && (flags & grip::F_OBJECT)) say("Markoló: tárgy érzékelve, tartja.");
  if ((ch & grip::F_FAULT) && (flags & grip::F_FAULT)) say("Markoló: TÚLÁRAM, a servo elengedve.");
  if ((ch & grip::F_NOSENSOR) && (flags & grip::F_NOSENSOR)) say("Markoló: az áramérzékelő (INA219) nem válaszol.");
  G.lastFlags = flags;
}

static void pollGripper(uint32_t now) {
  if (!G.online && now < G.nextTry) return;
  grip::Status s;
  if (!gripRequest(grip::makeStatusReq(), s)) {
    if (!G.online) G.nextTry = now + 2000;
    else if (++G.fails >= 3) {
      G.online = false;
      G.nextTry = now + 2000;
      say("A markoló nem elérhető.");
    }
    return;
  }
  if (!G.online) {
    G.lastFlags = s.flags;
    say("A markoló elérhető.");
  }
  G.online = true;
  G.fails = 0;
  G.st = s;
  gripNotify(s.flags);
}

static bool gripBusy() { return virt ? fabsf(vgTgt - vgPos) > 0.01f : (G.online && G.st.moving()); }

static bool doGrip(const Command &c) {
  if (virt) {
    if (c.flag == 0) {
      vgTgt = c.value;
      vgSpd = c.speed > 0 ? c.speed : 80.0f;
    } else {
      vgTgt = vgPos;
    }
    return true;
  }
  if (c.flag == 0 && !armed) {
    say("A mozgás nincs engedélyezve (ARM).");
    return false;
  }
  if (!G.online) {
    say("A markoló nem elérhető.");
    return false;
  }
  mks::Frame fr;
  if (c.flag == 1) fr = grip::makeRelease();
  else if (c.flag == 2) fr = grip::makeStop();
  else fr = grip::makeMove(static_cast<uint8_t>(c.value + 0.5f), static_cast<uint8_t>(c.speed), static_cast<uint16_t>(c.angles[0]));
  grip::Status s;
  if (gripRequest(fr, s)) {
    G.st = s;
    gripNotify(s.flags);
    return true;
  }
  say("A markoló nem válaszol.");
  return false;
}

static bool physicalOnly(const char *what) {
  if (!virt) return false;
  say("%s: fizikai művelet, kapcsolj Fizikai módba.", what);
  return true;
}

static void execute(const Command &c, bool fromWs) {
  const size_t j = static_cast<size_t>(c.joint < 0 ? 0 : c.joint);
  switch (c.cmd) {
    case Cmd::PING:
      lastPing = millis();
      break;
    case Cmd::MODE:
      seqAbort("módváltás");
      if (c.flag == 1) {
        if (!virt) {
          stopAllPhysical();
          armed = false;
          for (size_t i = 0; i < NUM_AXES; i++) vtgt[i] = vdeg[i];
        }
        virt = true;
        say("Virtuális mód: a kar nem mozog, a felület szimulál.");
      } else {
        stopAllVirtual();
        armed = false;
        virt = false;
        say("Fizikai mód: a mozgáshoz ARM kell.");
      }
      break;
    case Cmd::SYNC:
      for (size_t i = 0; i < NUM_AXES; i++)
        if (S[i].online && refd[i]) vdeg[i] = vtgt[i] = S[i].deg;
        else say("J%u kihagyva (nem elérhető vagy nincs referenciázva).", static_cast<unsigned>(i + 1));
      say("A virtuális szögek a fizikaihoz igazítva.");
      break;
    case Cmd::ARM:
      if (c.flag) {
        if (virt) { say("Virtuális módban nincs ARM (kapcsolj Fizikai módba)."); break; }
        armed = true;
        armFromWs = fromWs;
        lastPing = millis();
        say("ARM bekapcsolva%s.", fromWs ? " (kapcsolatfigyeléssel)" : "");
      } else {
        stopAllPhysical();
        armed = false;
        say("ARM kikapcsolva, lassú leállás.");
      }
      break;
    case Cmd::ESTOP:
      seqAbort("vesz-stop");
      estopAll();
      say("VÉSZSTOP elküldve minden motornak, ARM kikapcsolva.");
      break;
    case Cmd::STOP:
      if (c.joint < 0) {
        seqAbort("stop");
        stopAllVirtual();
        if (!virt) stopAllPhysical();
      } else if (virt) {
        vtgt[j] = vdeg[j];
      } else if (S[j].online) {
        axes[j]->stop();
      }
      break;
    case Cmd::ENABLE:
      if (physicalOnly("en")) break;
      for (size_t i = 0; i < NUM_AXES; i++) {
        if (c.joint >= 0 && i != j) continue;
        if (!S[i].online) continue;
        const AxisResult r = axes[i]->setEnable(c.flag == 1);
        if (r != AxisResult::OK) say("J%u engedélyezési hiba: %s", static_cast<unsigned>(i + 1), toString(r));
      }
      break;
    case Cmd::ZERO: {
      if (physicalOnly("zero")) break;
      if (!S[j].online) { say("J%u nem elérhető.", static_cast<unsigned>(j + 1)); break; }
      const AxisResult r = axes[j]->setZero();
      if (r == AxisResult::OK) refd[j] = true;
      say(r == AxisResult::OK ? "J%u nullpont beallitva (referenciazva)." : "J%u nullázási hiba.", static_cast<unsigned>(j + 1));
      break;
    }
    case Cmd::REF: {
      if (physicalOnly("ref")) break;
      seqAbort("referencia felvetel");
      linHalt("referencia felvetel");
      int ok = 0, skipped = 0;
      for (size_t i = 0; i < NUM_AXES; i++) {
        if (!S[i].online) { skipped++; continue; }
        if (S[i].st != 1) { say("J%u mozog, a referencia nem vehető fel.", static_cast<unsigned>(i + 1)); continue; }
        if (axes[i]->setZero() == AxisResult::OK) {
          refd[i] = true;
          S[i].deg = 0;
          ok++;
        } else {
          say("J%u nullázási hiba.", static_cast<unsigned>(i + 1));
        }
      }
      say("Referencia: %d ízület referenciázva%s. A jelenlegi állás a 0°.", ok, skipped ? ", az offline kihagyva" : "");
      break;
    }
    case Cmd::MOVE:
      linHalt("kezi mozgas");
      moveJoint(j, c.value, c.speed > 0 ? c.speed : DEFAULT_DPS);
      break;
    case Cmd::JOG:
      linHalt("kezi mozgas");
      moveJoint(j, curAngle(j) + c.value, c.speed > 0 ? c.speed : DEFAULT_DPS);
      break;
    case Cmd::MOVEJ:
      seqAbort("kezi mozgas");
      linHalt("kezi mozgas");
      moveAll(c.angles, c.speed);
      break;
    case Cmd::HOME: {
      seqAbort("home");
      linHalt("home");
      float z[NUM_AXES] = {};
      moveAll(z, c.speed);
      break;
    }
    case Cmd::MOVEL: {
      const kin::Pose p{c.angles[0], c.angles[1], c.angles[2], c.angles[3], c.angles[4], c.angles[5]};
      linBegin(kin::poseToFrame(p), c.speed);
      break;
    }
    case Cmd::JOGL: {
      kin::Frame base, g;
      if (linActive) {
        base = linGoal;
      } else {
        float q[NUM_AXES];
        for (size_t i = 0; i < NUM_AXES; i++) q[i] = curAngle(i);
        kin::forwardFrame(q, base);
      }
      g = base;
      const int ax = c.joint;
      if (ax < 3) {
        g.p[ax] += c.value;
      } else {  // forgatás a talp (világ) tengelye körül
        float w[3] = {0, 0, 0}, rd[9];
        w[ax - 3] = c.value * 0.017453292f;
        kin::rotExp(w, rd);
        kin::rotMul(rd, base.R, g.R);
      }
      linBegin(g, c.speed);
      break;
    }
    case Cmd::GRIP:
      doGrip(c);
      break;
    case Cmd::SMOOTH:
      smoothOn = c.flag != 0;
      say("Sima (S-görbe) mozgás: %s.", smoothOn ? "be" : "ki");
      break;
    case Cmd::GRIPCFG: {
      if (physicalOnly("gripcfg")) break;
      if (!G.online) { say("A markoló nem elérhető."); break; }
      grip::Status s;
      if (gripRequest(grip::makeSetup(static_cast<uint16_t>(c.angles[0]), static_cast<uint16_t>(c.angles[1])), s))
        say("Markoló: nyitott %.0f µs, zárt %.0f µs (elmentve a csomóponton).", c.angles[0], c.angles[1]);
      else say("A markoló nem válaszol.");
      break;
    }
    case Cmd::SEQ_RUN:
      linHalt("szekvencia");
      seqStart(c.name, c.flag == 1);
      break;
    case Cmd::SEQ_STOP:
      if (seqPhase == SeqPhase::IDLE) break;
      seqAbort("kérésre");
      if (virt) stopAllVirtual();
      else stopAllPhysical();
      break;
    case Cmd::LEARN:
      if (c.flag) {
        if (physicalOnly("learn")) break;
        if (!S[j].online) { say("J%u nem elérhető.", static_cast<unsigned>(j + 1)); break; }
        learnJoint = static_cast<int>(j);
        lMin = lMax = S[j].deg;
        say("J%u határtanítás: told kézzel a két végállásig (előbb támaszd alá, majd en %u 0).",
            static_cast<unsigned>(j + 1), static_cast<unsigned>(j + 1));
      } else if (learnJoint >= 0) {
        char b[120];
        if (buildLearnedJson(b, sizeof b, learnJoint + 1, lMin, lMax)) webBroadcast(b);
        say("J%d tanított tartomány: %.1f ... %.1f°", learnJoint + 1, lMin, lMax);
        learnJoint = -1;
      }
      break;
    case Cmd::CFG_GET:
      sendConfig();
      sendKin();
      break;
    case Cmd::CFG_SET:
      cfgs[j] = c.cfg;
      axes[j]->setConfig(cfgs[j]);
      settingsSaveAxes(cfgs);
      sendConfig();
      say("J%u konfiguráció mentve.", static_cast<unsigned>(j + 1));
      break;
    case Cmd::WIFI_SET:
      strlcpy(wifiCfg.ssid, c.ssid, sizeof wifiCfg.ssid);
      strlcpy(wifiCfg.pass, c.pass, sizeof wifiCfg.pass);
      settingsSaveWifi(wifiCfg);
      say("WiFi mentve (%s), újraindítás...", wifiCfg.ssid);
      rebootAt = millis() + 1000;
      break;
    case Cmd::WIFI_GET:
      sendNet();
      break;
    case Cmd::REBOOT:
      say("Újraindítás...");
      rebootAt = millis() + 500;
      break;
    case Cmd::HELP:
      say("mode virtual|physical | ref | arm 0|1 | estop | stop <j|all> | home [fok/s] | sync | ping");
      say("move j fok [fok/s] | jog j fok [fok/s] | movej a1..aN [fok/s] | seq run|loop <név> | seq stop");
      say("smooth 0|1 (sima S-görbe mozgás)");
      say("movel x y z rx ry rz [mm/s] | jogl x|y|z|rx|ry|rz mm|fok [mm/s]");
      say("grip <0-100|open|close> [%/s] [mA] | grip stop | grip release | gripcfg <µs nyitott> <µs zárt>");
      say("en <j|all> 0|1 | zero j | learn j 0|1 | cfg? | cfg j áttétel inv min max rpm acc | wifi ssid|jelszó | wifi? | reboot");
      break;
  }
}

static void handleLine(const char *line, bool fromWs) {
  Command c;
  const char *err = "";
  if (!parseCommand(line, NUM_AXES, c, err)) {
    if (line[0]) say("Hiba: %s", err);
    return;
  }
  execute(c, fromWs);
}

static void pollAxes(uint32_t now) {
  bool probed = false;
  for (size_t i = 0; i < NUM_AXES; i++) {
    AxisState &s = S[i];
    if (!s.online) {
      if (probed || now < s.nextTry) continue;  // offline tengelyt ritkán és egyenként kérdezünk
      probed = true;
    }
    float deg = 0;
    if (axes[i]->readAngleDeg(deg) != AxisResult::OK) {
      if (!s.online) {
        s.nextTry = now + 2000;
      } else if (++s.fails >= 3) {
        s.online = false;
        refd[i] = false;
        s.nextTry = now + 2000;
        say("J%u nem elérhető, a referencia elveszett.", static_cast<unsigned>(i + 1));
      }
      continue;
    }
    if (!s.online) {
      refd[i] = false;  // újraindult motor: a nullpontja ismeretlen
      say("J%u elérhető (referenciafelvétel szükséges).", static_cast<unsigned>(i + 1));
    }
    s.online = true;
    s.fails = 0;
    s.deg = deg;
    uint8_t st = 0;
    bool en = false;
    if (axes[i]->readStatus(st) == AxisResult::OK) s.st = st;
    if (axes[i]->readEnabled(en) == AxisResult::OK) s.en = en;
    if (learnJoint == static_cast<int>(i)) {
      if (deg < lMin) lMin = deg;
      if (deg > lMax) lMax = deg;
    }
  }
}

static void broadcastStatus() {
  AxisSnap snaps[NUM_AXES];
  for (size_t i = 0; i < NUM_AXES; i++)
    snaps[i] = AxisSnap{cfgs[i].id, S[i].online, S[i].en, S[i].st, S[i].deg, vdeg[i], refd[i]};
  static_assert(NUM_AXES == KIN_JOINTS, "a kinematikai modell 6 izuletre keszult");
  float q[NUM_AXES];
  for (size_t i = 0; i < NUM_AXES; i++) q[i] = curAngle(i);
  kin::Pose tp;
  kin::forward(q, tp);
  const float tcp[6] = {tp.x, tp.y, tp.z, tp.rx, tp.ry, tp.rz};
  GripSnap gs;
  if (virt) gs = GripSnap{G.online, true, static_cast<uint8_t>(vgPos + 0.5f), static_cast<uint8_t>(vgTgt + 0.5f), 0,
                          static_cast<uint8_t>(fabsf(vgTgt - vgPos) > 0.01f ? grip::F_MOVING : 0)};
  else gs = GripSnap{G.online, false, G.st.pos, G.st.target, G.st.mA, G.st.flags};
  char b[1250];
  const int step = seqPhase == SeqPhase::IDLE ? 0 : seqIdx + 1;
  if (buildStatusJson(b, sizeof b, snaps, NUM_AXES, armed, virt, webClients(), learnJoint >= 0 ? learnJoint + 1 : 0,
                      lMin, lMax, step, seqPhase == SeqPhase::IDLE ? 0 : seqN, tcp, &gs))
    webBroadcast(b);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  settingsLoad(cfgs, wifiCfg);
  dataBegin();
  if (!bus.begin(PIN_CAN_TX, PIN_CAN_RX)) {
    Serial.println("TWAI inditasi hiba.");
    while (true) delay(1000);
  }
  for (size_t i = 0; i < NUM_AXES; i++) {
    axes[i] = new Axis(bus, cfgs[i]);
    axes[i]->setTimeoutMs(30);
    vdeg[i] = vtgt[i] = 0;
    vspd[i] = DEFAULT_DPS;
  }
  webBegin(wifiCfg.ssid, wifiCfg.pass);
  say("Kész. %s, SSID: %s, IP: %s (http://armold.local). Virtuális mód.", webMode(), webSsid(), webIp());
}

void loop() {
  static uint32_t lastPoll = 0;
  static char line[128];
  static size_t ln = 0;
  const uint32_t now = millis();

  while (Serial.available()) {  // soros konzol
    const char ch = Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') {
      line[ln] = 0;
      if (ln) handleLine(line, false);
      ln = 0;
    } else if (ln < sizeof(line) - 1) {
      line[ln++] = ch;
    }
  }

  char cmdLine[128];
  for (int k = 0; k < 4 && webPopCommand(cmdLine, sizeof cmdLine); k++) handleLine(cmdLine, true);

  if (webOtaActive() && !otaHandled) {  // firmware-frissítés: a kar álljon meg
    seqAbort("firmware-frissítés");
    estopAll();
    otaHandled = true;
  }

  simStep(now);
  seqTick(now);
  linTick(now);
  jpTick(now);

  if (!webOtaActive() && now - lastPoll >= STATUS_PERIOD_MS) {
    lastPoll = now;
    pollAxes(now);
    pollGripper(now);
    broadcastStatus();
  }

  if (armed && armFromWs && now - lastPing > WATCHDOG_MS) {  // a böngésző eltűnt
    seqAbort("a kapcsolat megszakadt");
    stopAllPhysical();
    armed = false;
    say("A kapcsolat megszakadt: ARM kikapcsolva, lassú leállás.");
  }

  webTick();
  if (rebootAt && millis() > rebootAt) ESP.restart();
  delay(1);
}
