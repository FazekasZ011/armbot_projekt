#pragma once
#include <axis.h>
#include "config.h"

struct WifiCfg {
  char ssid[33];
  char pass[65];
};

void settingsLoad(AxisConfig *axes, WifiCfg &wifi);  // hiányzó adatnál gyári értékek
void settingsSaveAxes(const AxisConfig *axes);
void settingsSaveWifi(const WifiCfg &wifi);

// Mentett pozíciók és szekvenciák (szöveges fájlok a flashen, LittleFS). Név: "positions" vagy "sequences".
constexpr size_t DATA_MAX = 8192;
bool dataBegin();
bool dataRead(const char *name, char *buf, size_t cap);   // false, ha nincs fájl (buf üres)
bool dataWrite(const char *name, const char *data, size_t len);
