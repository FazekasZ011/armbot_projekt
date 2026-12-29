// v0.10.2 - Gripper csomópont (CAN ID 10): MG90S servo + INA219 áramfigyelés, ESP32-C3 SuperMini.
// Protokoll: docs/can-protocol.md. Indításkor a servo nincs hajtva; az első mozgásparancs kapcsolja be.
// Soros teszt (115200): open, close, g <0-100> [sebesseg] [mA-hatar], stop, rel, setup <usNyitott> <usZart>.
#include <Preferences.h>
#include <Wire.h>
#include <gripper_ctl.h>
#include <gripper_protocol.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <twai_bus.h>
#include "config.h"

static TwaiBus bus;
static GripperCtl ctl;

static Preferences prefs;
static bool sensorOk = false;
static float ampsMa = 0;  // szűrt áram
static uint16_t lastUs = 0xFFFF;

static uint8_t inaAddr = INA_ADDR;
static uint32_t inaRetryAt = 0;

static bool inaRead(int16_t &raw) {
  Wire.beginTransmission(inaAddr);
  Wire.write(0x01);  // söntfeszültség, 10 µV/bit
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(static_cast<int>(inaAddr), 2) != 2) return false;
  const int hi = Wire.read(), lo = Wire.read();
  raw = static_cast<int16_t>((hi << 8) | lo);
  return true;
}

static void writeServo(uint16_t us) {
  if (us == lastUs) return;
  lastUs = us;
  ledcWrite(PIN_SERVO, us ? static_cast<uint32_t>(us) * 16384UL / 20000UL : 0);  // 14 bit, 50 Hz
}

static void reply() { bus.send(grip::makeStatusReply(ctl.status())); }

static void apply(const grip::Request &r, uint32_t now) {
  switch (r.code) {
    case grip::MOVE: ctl.move(r.pos, r.speed, r.limitMa, now); break;
    case grip::STOP: ctl.stop(); break;
    case grip::RELEASE: ctl.release(); break;
    case grip::SETUP:
      ctl.setup(r.usOpen, r.usClose);
      prefs.putUShort("open", r.usOpen);
      prefs.putUShort("close", r.usClose);
      break;
    case grip::STATUS: break;
  }
}

static void serialLine(char *s, uint32_t now) {
  char *argv[4];
  int n = 0;
  for (char *t = strtok(s, " \t"); t && n < 4; t = strtok(nullptr, " \t")) argv[n++] = t;
  if (!n) return;
  grip::Request r{};
  if (!strcasecmp(argv[0], "open")) { r.code = grip::MOVE; r.pos = 100; }
  else if (!strcasecmp(argv[0], "close")) { r.code = grip::MOVE; r.pos = 0; }
  else if (!strcasecmp(argv[0], "g") && n >= 2) {
    r.code = grip::MOVE;
    r.pos = static_cast<uint8_t>(constrain(atoi(argv[1]), 0, 100));
    if (n >= 3) r.speed = static_cast<uint8_t>(constrain(atoi(argv[2]), 0, 255));
    if (n >= 4) r.limitMa = static_cast<uint16_t>(constrain(atoi(argv[3]), 0, 3000));
  } else if (!strcasecmp(argv[0], "stop")) r.code = grip::STOP;
  else if (!strcasecmp(argv[0], "rel")) r.code = grip::RELEASE;
  else if (!strcasecmp(argv[0], "setup") && n >= 3) {
    r.code = grip::SETUP;
    r.usOpen = static_cast<uint16_t>(atoi(argv[1]));
    r.usClose = static_cast<uint16_t>(atoi(argv[2]));
    if (r.usOpen < 500 || r.usOpen > 2500 || r.usClose < 500 || r.usClose > 2500) { Serial.println("500..2500 us"); return; }
  } else { Serial.println("open | close | g <0-100> [seb] [mA] | stop | rel | setup <us nyitott> <us zart>"); return; }
  apply(r, now);
}

void setup() {
  Serial.begin(115200);
  delay(300);
  prefs.begin("grip", false);
  GripperParams p;
  p.usOpen = prefs.getUShort("open", p.usOpen);
  p.usClose = prefs.getUShort("close", p.usClose);
  ctl.begin(p);
  ledcAttach(PIN_SERVO, 50, 14);
  ledcWrite(PIN_SERVO, 0);  // nincs impulzus: a servo nincs hajtva
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.setTimeOut(5);
  if (!bus.begin(PIN_CAN_TX, PIN_CAN_RX)) {
    Serial.println("TWAI inditasi hiba.");
    while (true) delay(1000);
  }
  // I2C-scan: megmutatja, mi válaszol a buszon (az INA219 címe 0x40..0x4F, az A0/A1 jumperektől függ)
  Serial.printf("I2C scan (SDA GPIO%d, SCL GPIO%d):", PIN_SDA, PIN_SCL);
  int found = 0;
  bool inaFound = false;
  for (uint8_t a = 0x08; a < 0x78; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf(" 0x%02X", a);
      found++;
      if (!inaFound && a >= 0x40 && a <= 0x4F) { inaAddr = a; inaFound = true; }
    }
  }
  if (!found) Serial.print(" semmi nem valaszol (kabelezes / tap / pull-up?)");
  Serial.println();
  if (inaFound) Serial.printf("INA219 cim: 0x%02X\n", inaAddr);
  else Serial.println("Nincs INA219 (0x40-0x4F): az aramfigyeles ki van kapcsolva, a tobbi mukodik.");
  Serial.println("Gripper kesz (CAN ID 10). Servo nincs hajtva az elso parancsig.");
}

void loop() {
  static uint32_t lastTick = 0, lastPrint = 0;
  static char line[48];
  static size_t ln = 0;
  uint32_t now = millis();

  mks::Frame f;
  while (bus.receive(f, 0)) {
    grip::Request r;
    if (!grip::parseRequest(f, r)) continue;
    apply(r, millis());
    if (f.id == grip::ID) reply();
  }

  while (Serial.available()) {
    const char ch = Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') { line[ln] = 0; serialLine(line, now); ln = 0; }
    else if (ln < sizeof line - 1) line[ln++] = ch;
  }

  if (now - lastTick >= LOOP_MS) {
    lastTick = now;
    int16_t raw;
    if (!sensorOk && now < inaRetryAt) {
      // hibás szenzor: ritkán próbáljuk újra, hogy ne árasszuk el a buszt
    } else if (inaRead(raw)) {
      sensorOk = true;
      const float ma = fabsf(static_cast<float>(raw)) * 10.0f / SHUNT_MOHM;
      ampsMa += 0.4f * (ma - ampsMa);
    } else {
      sensorOk = false;
      ampsMa = 0;
      inaRetryAt = now + 1000;
    }
    ctl.update(now, static_cast<uint16_t>(ampsMa), sensorOk);
    writeServo(ctl.servoUs());
  }

  {  // naplózás: mozgás közben 100 ms-onként (pozíció, áram), egyébként csak változáskor; a tartós jelzők (tárgy/hiba) nem ismétlődnek
    static uint8_t lastFlags = 0xFF;
    const grip::Status s = ctl.status();
    const bool changed = s.flags != lastFlags;
    if ((s.moving() && now - lastPrint >= 100) || changed) {
      lastPrint = now;
      lastFlags = s.flags;
      Serial.printf("pos %u%% cel %u%% %u mA flags %u%s%s%s%s\n", s.pos, s.target, s.mA, s.flags, s.moving() ? " MOZOG" : "",
                    s.object() ? " TARGY(aramkorlat)" : "", s.fault() ? " HIBA(tularam, servo elengedve)" : "", s.released() ? " ELENGEDVE" : "");
    }
  }

  delay(1);
}
