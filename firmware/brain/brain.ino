// v0.3.0 - Robotkar agy: CAN-master + WiFi/WebSocket vezérlés + soros konzol.
// Indításkor nincs mozgás: a mozgást az ARM kapcsoló engedélyezi.
#include <axis.h>
#include <cmd_parser.h>
#include <json_out.h>
#include <stdarg.h>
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

static bool armed = false;
static bool armFromWs = false;
static uint32_t lastPing = 0;
static int learnJoint = -1;
static float lMin = 0, lMax = 0;
static uint32_t rebootAt = 0;
static bool otaHandled = false;

static void say(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void say(const char *fmt, ...) {
  char m[160];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(m, sizeof m, fmt, ap);
  va_end(ap);
  Serial.println(m);
  char j[300];
  if (buildLogJson(j, sizeof j, m)) webBroadcast(j);
}

static void sendConfig() {
  char b[900];
  if (buildConfigJson(b, sizeof b, cfgs, NUM_AXES)) webBroadcast(b);
}

static void sendNet() {
  char b[200];
  if (buildNetJson(b, sizeof b, webMode(), webIp(), webSsid())) webBroadcast(b);
}

static void stopAll() {
  for (size_t i = 0; i < NUM_AXES; i++)
    if (S[i].online) axes[i]->stop();
}

static void estopAll() {
  bus.send(mks::makeFrame(0, mks::EMERGENCY_STOP));  // broadcast, nincs válasz
  armed = false;
}

static void doMove(const Command &c) {
  if (!armed) { say("Nincs engedelyezve a mozgas (ARM)."); return; }
  const size_t j = static_cast<size_t>(c.joint);
  if (!S[j].online) { say("J%u offline.", static_cast<unsigned>(j + 1)); return; }
  const float target = (c.cmd == Cmd::MOVE) ? c.value : S[j].deg + c.value;
  float rpm = axes[j]->rpmForDegPerSec(c.speed > 0 ? c.speed : DEFAULT_DPS);
  if (rpm < 1.0f) rpm = 1.0f;
  if (rpm > 3000.0f) rpm = 3000.0f;
  uint8_t st = 0;
  const AxisResult r = axes[j]->moveToDeg(target, static_cast<uint16_t>(rpm + 0.5f), st);
  if (r != AxisResult::OK)
    say("J%u mozgas hiba: %s (cel %.1f fok)", static_cast<unsigned>(j + 1), toString(r), target);
}

static void execute(const Command &c, bool fromWs) {
  const size_t j = static_cast<size_t>(c.joint < 0 ? 0 : c.joint);
  switch (c.cmd) {
    case Cmd::PING:
      lastPing = millis();
      break;
    case Cmd::ARM:
      if (c.flag) {
        armed = true;
        armFromWs = fromWs;
        lastPing = millis();
        say("ARM bekapcsolva%s.", fromWs ? " (kapcsolat-figyelessel)" : "");
      } else {
        stopAll();
        armed = false;
        say("ARM kikapcsolva, lassu stop.");
      }
      break;
    case Cmd::ESTOP:
      estopAll();
      say("VESZSTOP elkuldve minden motornak, ARM kikapcsolva.");
      break;
    case Cmd::STOP:
      if (c.joint < 0) stopAll();
      else if (S[j].online) axes[j]->stop();
      break;
    case Cmd::ENABLE:
      for (size_t i = 0; i < NUM_AXES; i++) {
        if (c.joint >= 0 && i != j) continue;
        if (!S[i].online) continue;
        const AxisResult r = axes[i]->setEnable(c.flag == 1);
        if (r != AxisResult::OK) say("J%u enable hiba: %s", static_cast<unsigned>(i + 1), toString(r));
      }
      break;
    case Cmd::ZERO: {
      if (!S[j].online) { say("J%u offline.", static_cast<unsigned>(j + 1)); break; }
      const AxisResult r = axes[j]->setZero();
      say(r == AxisResult::OK ? "J%u nullpont beallitva." : "J%u nullazas hiba.", static_cast<unsigned>(j + 1));
      break;
    }
    case Cmd::MOVE:
    case Cmd::JOG:
      doMove(c);
      break;
    case Cmd::LEARN:
      if (c.flag) {
        if (!S[j].online) { say("J%u offline.", static_cast<unsigned>(j + 1)); break; }
        learnJoint = static_cast<int>(j);
        lMin = lMax = S[j].deg;
        say("J%u hatar-tanitas: told kezzel a ket vegallasig (elobb tamaszd ala, majd en %u 0).",
            static_cast<unsigned>(j + 1), static_cast<unsigned>(j + 1));
      } else if (learnJoint >= 0) {
        char b[120];
        if (buildLearnedJson(b, sizeof b, learnJoint + 1, lMin, lMax)) webBroadcast(b);
        say("J%d tanitott tartomany: %.1f ... %.1f fok", learnJoint + 1, lMin, lMax);
        learnJoint = -1;
      }
      break;
    case Cmd::CFG_GET:
      sendConfig();
      break;
    case Cmd::CFG_SET:
      cfgs[j] = c.cfg;
      axes[j]->setConfig(cfgs[j]);
      settingsSaveAxes(cfgs);
      sendConfig();
      say("J%u konfiguracio mentve.", static_cast<unsigned>(j + 1));
      break;
    case Cmd::WIFI_SET:
      strlcpy(wifiCfg.ssid, c.ssid, sizeof wifiCfg.ssid);
      strlcpy(wifiCfg.pass, c.pass, sizeof wifiCfg.pass);
      settingsSaveWifi(wifiCfg);
      say("WiFi mentve (%s), ujrainditas...", wifiCfg.ssid);
      rebootAt = millis() + 1000;
      break;
    case Cmd::WIFI_GET:
      sendNet();
      break;
    case Cmd::REBOOT:
      say("Ujrainditas...");
      rebootAt = millis() + 500;
      break;
    case Cmd::HELP:
      say("ping | arm 0|1 | estop | stop <j|all> | en <j|all> 0|1 | zero j | move j fok [fok/s] | jog j fok [fok/s]");
      say("learn j 0|1 | cfg? | cfg j attetel inv min max rpm acc | wifi ssid|jelszo | wifi? | reboot");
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
        s.nextTry = now + 2000;
        say("J%u offline.", static_cast<unsigned>(i + 1));
      }
      continue;
    }
    if (!s.online) say("J%u online.", static_cast<unsigned>(i + 1));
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
    snaps[i] = AxisSnap{cfgs[i].id, S[i].online, S[i].en, S[i].st, S[i].deg};
  char b[900];
  if (buildStatusJson(b, sizeof b, snaps, NUM_AXES, armed, webClients(), learnJoint >= 0 ? learnJoint + 1 : 0, lMin,
                      lMax))
    webBroadcast(b);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  settingsLoad(cfgs, wifiCfg);
  if (!bus.begin(PIN_CAN_TX, PIN_CAN_RX)) {
    Serial.println("TWAI inditasi hiba.");
    while (true) delay(1000);
  }
  for (size_t i = 0; i < NUM_AXES; i++) {
    axes[i] = new Axis(bus, cfgs[i]);
    axes[i]->setTimeoutMs(30);
  }
  webBegin(wifiCfg.ssid, wifiCfg.pass);
  say("Kesz. %s, SSID: %s, IP: %s (http://armold.local). Mozgas: ARM kell.", webMode(), webSsid(), webIp());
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
    estopAll();
    otaHandled = true;
  }

  if (!webOtaActive() && now - lastPoll >= STATUS_PERIOD_MS) {
    lastPoll = now;
    pollAxes(now);
    broadcastStatus();
  }

  if (armed && armFromWs && now - lastPing > WATCHDOG_MS) {  // a böngésző eltűnt
    stopAll();
    armed = false;
    say("Kapcsolat megszakadt: ARM kikapcsolva, lassu stop.");
  }

  webTick();
  if (rebootAt && millis() > rebootAt) ESP.restart();
  delay(1);
}
