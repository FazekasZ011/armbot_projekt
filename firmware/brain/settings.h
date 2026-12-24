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
