#include "settings.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <string.h>

namespace {

// Gyári értékek (Armold, 26:1). A határok és sebességek induló becslések, a kar mechanikáján ellenőrizendők.
const AxisConfig DEFAULTS[NUM_AXES] = {
    {1, 26.0f, false, -90.0f, 90.0f, 130, 50},
    {2, 26.0f, false, -60.0f, 60.0f, 130, 50},
    {3, 26.0f, false, -90.0f, 90.0f, 130, 50},
    {4, 26.0f, false, -90.0f, 90.0f, 200, 50},
    {5, 26.0f, false, -80.0f, 80.0f, 200, 50},
    {6, 26.0f, false, -150.0f, 150.0f, 200, 50},
};

struct AxesBlob {
  uint32_t magic;
  AxisConfig axes[NUM_AXES];
};
constexpr uint32_t MAGIC = 0xA2307001u;

}  // namespace

void settingsLoad(AxisConfig *axes, WifiCfg &wifi) {
  Preferences p;
  p.begin("arm", false);
  AxesBlob b;
  const size_t got = p.getBytes("axes", &b, sizeof b);
  if (got == sizeof b && b.magic == MAGIC) memcpy(axes, b.axes, sizeof b.axes);
  else memcpy(axes, DEFAULTS, sizeof DEFAULTS);
  for (size_t i = 0; i < NUM_AXES; i++) axes[i].id = static_cast<uint8_t>(i + 1);

  memset(&wifi, 0, sizeof wifi);
  String s = p.getString("ssid", "");
  String w = p.getString("pass", "");
  strlcpy(wifi.ssid, s.c_str(), sizeof wifi.ssid);
  strlcpy(wifi.pass, w.c_str(), sizeof wifi.pass);
  p.end();
}

void settingsSaveAxes(const AxisConfig *axes) {
  AxesBlob b;
  b.magic = MAGIC;
  memcpy(b.axes, axes, sizeof b.axes);
  Preferences p;
  p.begin("arm", false);
  p.putBytes("axes", &b, sizeof b);
  p.end();
}

void settingsSaveWifi(const WifiCfg &wifi) {
  Preferences p;
  p.begin("arm", false);
  p.putString("ssid", wifi.ssid);
  p.putString("pass", wifi.pass);
  p.end();
}

bool dataBegin() { return LittleFS.begin(true); }

bool dataRead(const char *name, char *buf, size_t cap) {
  buf[0] = 0;
  char path[32];
  snprintf(path, sizeof path, "/%s.txt", name);
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  const size_t n = f.read(reinterpret_cast<uint8_t *>(buf), cap - 1);
  buf[n] = 0;
  f.close();
  return true;
}

bool dataWrite(const char *name, const char *data, size_t len) {
  char path[32];
  snprintf(path, sizeof path, "/%s.txt", name);
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  const size_t w = len ? f.write(reinterpret_cast<const uint8_t *>(data), len) : 0;
  f.close();
  return w == len;
}
