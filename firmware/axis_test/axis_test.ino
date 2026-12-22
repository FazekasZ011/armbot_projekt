// v0.2.1 - Tengelyteszt soros parancsokkal (1-6 motor). Alacsony sebesség, szoftveres határok.
#include <axis.h>
#include <twai_bus.h>
#include <stdlib.h>
#include "config.h"

TwaiBus bus;
Axis axes[NUM_AXES] = {Axis(bus, AXES[0]), Axis(bus, AXES[1]), Axis(bus, AXES[2]),
                       Axis(bus, AXES[3]), Axis(bus, AXES[4]), Axis(bus, AXES[5])};
size_t sel = 0;
float speedRpm = 30.0f;

static void report(AxisResult r) { Serial.printf("Hiba: %s\n", toString(r)); }

static void printHelp() {
  Serial.println("a <id> tengely   s allapot   p szog   n enable allapot   1 enable   0 disable");
  Serial.println("z nullpont (a jelenlegi helyzet legyen 0)   m <fok> mozgas   v <rpm> sebesseg   t lassu stop");
  Serial.println("x vesz-stop (tengely)   X vesz-stop MINDEN motor (broadcast)   b busz   h sugo");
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
