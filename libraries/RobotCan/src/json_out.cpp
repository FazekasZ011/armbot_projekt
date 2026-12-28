#include "json_out.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

namespace {

struct Out {
  char *p;
  size_t cap;
  size_t n;
  bool ok;
};

void app(Out &o, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void app(Out &o, const char *fmt, ...) {
  if (!o.ok) return;
  va_list ap;
  va_start(ap, fmt);
  const int r = vsnprintf(o.p + o.n, o.cap - o.n, fmt, ap);
  va_end(ap);
  if (r < 0 || static_cast<size_t>(r) >= o.cap - o.n) o.ok = false;
  else o.n += static_cast<size_t>(r);
}

size_t done(const Out &o) { return o.ok ? o.n : 0; }

}  // namespace

size_t jsonEscape(char *dst, size_t cap, const char *src) {
  if (cap == 0) return 0;
  size_t n = 0;
  for (; *src; ++src) {
    const unsigned char c = static_cast<unsigned char>(*src);
    char tmp[8];
    const char *rep = nullptr;
    if (c == '"') rep = "\\\"";
    else if (c == '\\') rep = "\\\\";
    else if (c == '\n') rep = "\\n";
    else if (c == '\r') rep = "\\r";
    else if (c == '\t') rep = "\\t";
    else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
    if (rep) {
      const size_t l = strlen(rep);
      if (n + l >= cap) break;
      memcpy(dst + n, rep, l);
      n += l;
    } else {
      if (n + 1 >= cap) break;
      dst[n++] = static_cast<char>(c);
    }
  }
  dst[n] = 0;
  return n;
}

size_t buildStatusJson(char *dst, size_t cap, const AxisSnap *a, size_t n, bool armed, bool virtualMode,
                       size_t clients, int learnId, float learnMin, float learnMax, int seqStep, int seqCount,
                       const float *tcp, const GripSnap *grip) {
  Out o{dst, cap, 0, true};
  app(o, "{\"t\":\"st\",\"mode\":%d,\"armed\":%d,\"cl\":%u,\"seq\":{\"i\":%d,\"n\":%d},"
         "\"learn\":{\"id\":%d,\"min\":%.2f,\"max\":%.2f},"
         "\"tcp\":[%.1f,%.1f,%.1f,%.1f,%.1f,%.1f],",
      virtualMode ? 1 : 0, armed ? 1 : 0, static_cast<unsigned>(clients), seqStep, seqCount, learnId, learnMin,
      learnMax, tcp[0], tcp[1], tcp[2], tcp[3], tcp[4], tcp[5]);
  if (grip)
    app(o, "\"gr\":{\"on\":%d,\"sim\":%d,\"p\":%u,\"t\":%u,\"ma\":%u,\"f\":%u},", grip->online ? 1 : 0, grip->sim ? 1 : 0, grip->pos, grip->target,
        grip->mA, grip->flags);
  app(o, "\"axes\":[");
  for (size_t i = 0; i < n; i++)
    app(o, "%s{\"id\":%u,\"on\":%d,\"en\":%d,\"s\":%u,\"d\":%.2f,\"v\":%.2f,\"rf\":%d}", i ? "," : "", a[i].id,
        a[i].online ? 1 : 0, a[i].enabled ? 1 : 0, a[i].status, a[i].deg, a[i].virt, a[i].ref ? 1 : 0);
  app(o, "]}");
  return done(o);
}

size_t buildConfigJson(char *dst, size_t cap, const AxisConfig *c, size_t n) {
  Out o{dst, cap, 0, true};
  app(o, "{\"t\":\"cfg\",\"axes\":[");
  for (size_t i = 0; i < n; i++)
    app(o, "%s{\"id\":%u,\"gear\":%.3f,\"inv\":%d,\"min\":%.1f,\"max\":%.1f,\"rpm\":%u,\"acc\":%u}", i ? "," : "",
        c[i].id, c[i].gearRatio, c[i].invert ? 1 : 0, c[i].minDeg, c[i].maxDeg, c[i].maxRpm, c[i].acc);
  app(o, "]}");
  return done(o);
}

size_t buildLogJson(char *dst, size_t cap, const char *msg) {
  char esc[256];
  jsonEscape(esc, sizeof esc, msg);
  Out o{dst, cap, 0, true};
  app(o, "{\"t\":\"log\",\"m\":\"%s\"}", esc);
  return done(o);
}

size_t buildNetJson(char *dst, size_t cap, const char *mode, const char *ip, const char *ssid) {
  char m[16], i[32], s[100];
  jsonEscape(m, sizeof m, mode);
  jsonEscape(i, sizeof i, ip);
  jsonEscape(s, sizeof s, ssid);
  Out o{dst, cap, 0, true};
  app(o, "{\"t\":\"net\",\"mode\":\"%s\",\"ip\":\"%s\",\"ssid\":\"%s\"}", m, i, s);
  return done(o);
}

size_t buildLearnedJson(char *dst, size_t cap, int id, float mn, float mx) {
  Out o{dst, cap, 0, true};
  app(o, "{\"t\":\"learned\",\"id\":%d,\"min\":%.2f,\"max\":%.2f}", id, mn, mx);
  return done(o);
}

size_t buildKinJson(char *dst, size_t cap, const KinModel &m) {
  Out o{dst, cap, 0, true};
  app(o, "{\"t\":\"kin\",\"ax\":[");
  for (size_t i = 0; i < KIN_JOINTS; i++)
    app(o, "%s{\"w\":[%.0f,%.0f,%.0f],\"p\":[%.1f,%.1f,%.1f]}", i ? "," : "", m.axis[i].w[0], m.axis[i].w[1],
        m.axis[i].w[2], m.axis[i].p[0], m.axis[i].p[1], m.axis[i].p[2]);
  app(o, "],\"r0\":[");
  for (int i = 0; i < 9; i++) app(o, "%s%.0f", i ? "," : "", m.r0[i]);
  app(o, "],\"p0\":[%.1f,%.1f,%.1f],\"draw\":[", m.p0[0], m.p0[1], m.p0[2]);
  for (size_t i = 0; i < KIN_DRAW_POINTS; i++)
    app(o, "%s{\"p\":[%.1f,%.1f,%.1f],\"k\":%u}", i ? "," : "", m.draw[i].p[0], m.draw[i].p[1], m.draw[i].p[2],
        m.draw[i].k);
  app(o, "]}");
  return done(o);
}
