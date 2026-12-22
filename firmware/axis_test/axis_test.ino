// v0.2.2 - Tengelyteszt soros parancsokkal (1-6 motor). Alacsony sebesség, szoftveres határok.
#include <axis.h>
#include <twai_bus.h>
#include <stdlib.h>
#include "config.h"

TwaiBus bus;
Axis axes[NUM_AXES] = {Axis(bus, AXES[0]), Axis(bus, AXES[1]), Axis(bus, AXES[2]),
                       Axis(bus, AXES[3]), Axis(bus, AXES[4]), Axis(bus, AXES[5])};
size_t sel = 0;
float speedRpm = 30.0f;

// Határ-tanítás: kézzel mozgatott ízületnél figyeli a legkisebb és legnagyobb szöget
bool learning = false;
size_t learnIdx = 0;
float lMin = 0, lMax = 0;
uint32_t lLast = 0, lPrint = 0;

static void report(AxisResult r) { Serial.printf("Hiba: %s\n", toString(r)); }

static void printHelp() {
  Serial.println("a <id> tengely   s allapot   p szog   n enable allapot   1 enable   0 disable");
  Serial.println("z nullpont (a jelenlegi helyzet legyen 0)   m <fok> mozgas   v <rpm> sebesseg   t lassu stop");
  Serial.println("L hatar-tanitas ki/be (elobb: z nullpont a fuggoleges alaphelyzetben, 0 elengedes, kezzel a ket vegallasig)");
  Serial.println("x vesz-stop (tengely)   X vesz-stop MINDEN motor (broadcast)   b busz   h sugo");
}

static void learnTick() {
  if (!learning || millis() - lLast < 100) return;
  lLast = millis();
  float deg = 0;
  if (axes[learnIdx].readAngleDeg(deg) != AxisResult::OK) {
    Serial.println("Olvasasi hiba, a tanitas leall.");
    learning = false;
    return;
  }
  if (deg < lMin) lMin = deg;
  if (deg > lMax) lMax = deg;
  if (millis() - lPrint >= 500) {
    lPrint = millis();
    Serial.printf("szog %.1f  min %.1f  max %.1f\n", deg, lMin, lMax);
  }
}

static void printLearned() {
  const AxisConfig &c = axes[learnIdx].config();
  const float margin = 3.0f;  // biztonsagi rahagyas a mechanikai utkozotol
  if (lMax - lMin <= 2 * margin) {
    Serial.println("Tul kicsi a bejart tartomany, nincs javaslat.");
    return;
  }
  Serial.printf("Javasolt sor a config.h-ba (%.0f fok rahagyassal):\n", margin);
  Serial.printf("    {%u, %.1ff, %s, %.1ff, %.1ff, %u, %u},\n", c.id, c.gearRatio, c.invert ? "true" : "false",
                lMin + margin, lMax - margin, c.maxRpm, c.acc);
}

static void handle(char *line) {
  const char c = line[0];
  char *arg = line + 1;
  while (*arg == ' ') arg++;
  Axis &ax = axes[sel];
  AxisResult r;

  switch (c) {
    case 'a': {
      const int id = atoi(arg);
      for (size_t i = 0; i < NUM_AXES; i++)
        if (axes[i].id() == id) sel = i;
      Serial.printf("Kivalasztott tengely: %u\n", axes[sel].id());
      break;
    }
    case 's': {
      uint8_t v = 0;
      r = ax.readStatus(v);
      if (r == AxisResult::OK) Serial.printf("Futasi allapot: %u\n", v); else report(r);
      break;
    }
    case 'p': {
      float deg = 0;
      int64_t counts = 0;
      r = ax.readAngleDeg(deg, &counts);
      if (r == AxisResult::OK) Serial.printf("Szog: %.2f fok (enkoder %lld)\n", deg, (long long)counts);
      else report(r);
      break;
    }
    case 'n': {
      bool en = false;
      r = ax.readEnabled(en);
      if (r == AxisResult::OK) Serial.printf("Engedelyezve: %d\n", en ? 1 : 0); else report(r);
      break;
    }
    case '1': r = ax.setEnable(true); Serial.println(r == AxisResult::OK ? "Enable ok" : toString(r)); break;
    case '0': r = ax.setEnable(false); Serial.println(r == AxisResult::OK ? "Disable ok (a tengely elengedve!)" : toString(r)); break;
    case 'z': r = ax.setZero(); Serial.println(r == AxisResult::OK ? "Nullpont beallitva" : toString(r)); break;
    case 'v': {
      speedRpm = atof(arg);
      if (speedRpm < 1.0f) speedRpm = 1.0f;
      if (speedRpm > ax.config().maxRpm) speedRpm = ax.config().maxRpm;
      Serial.printf("Motor sebesseg: %.0f RPM (max %u)\n", speedRpm, ax.config().maxRpm);
      break;
    }
    case 'm': {
      const float deg = atof(arg);
      uint8_t st = 0;
      r = ax.moveToDeg(deg, static_cast<uint16_t>(speedRpm), st);
      if (r == AxisResult::OK) Serial.printf("Mozgas indul (cel %.2f fok, valasz %u). Kovesd: p / s\n", deg, st);
      else report(r);
      break;
    }
    case 't': r = ax.stop(); Serial.println(r == AxisResult::OK ? "Lassu stop" : toString(r)); break;
    case 'x': r = ax.emergencyStop(); Serial.println(r == AxisResult::OK ? "VESZ-STOP" : toString(r)); break;
    case 'X': {
      const mks::Frame f = mks::makeFrame(0, mks::EMERGENCY_STOP);  // broadcast, nincs válasz
      Serial.println(bus.send(f) ? "VESZ-STOP elkuldve minden motornak" : "Kuldesi hiba");
      break;
    }
    case 'b': {
      int state; uint32_t t, rx, be;
      if (bus.counters(state, t, rx, be))
        Serial.printf("busz: allapot=%d tx_err=%lu rx_err=%lu bus_err=%lu\n", state, (unsigned long)t,
                      (unsigned long)rx, (unsigned long)be);
      break;
    }
    case 'L':
      if (!learning) {
        learning = true;
        learnIdx = sel;
        lMin = 1e9f;
        lMax = -1e9f;
        lLast = 0;
        Serial.println("HATAR-TANITAS: tamaszd ala a kart! '0' = tengely elengedese, majd told kezzel a ket vegallasig. Vege: L");
      } else {
        learning = false;
        printLearned();
      }
      break;
    case 'h': printHelp(); break;
    default: break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  if (!bus.begin(PIN_CAN_TX, PIN_CAN_RX)) {
    Serial.println("TWAI inditasi hiba.");
    while (true) delay(1000);
  }
  printHelp();
}

void loop() {
  learnTick();
  static char buf[40];
  static size_t n = 0;
  while (Serial.available()) {
    const char ch = Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') {
      buf[n] = 0;
      if (n > 0) handle(buf);
      n = 0;
    } else if (n < sizeof(buf) - 1) {
      buf[n++] = ch;
    }
  }
}
