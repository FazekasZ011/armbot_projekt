#include "sequence.h"
#include <stdlib.h>
#include <string.h>

bool findRecord(const char *text, const char *name, const char *&rec, size_t &len) {
  const size_t nl = strlen(name);
  if (nl == 0) return false;
  const char *p = text;
  while (*p) {
    const char *end = p;
    while (*end && *end != '\n') end++;
    size_t l = static_cast<size_t>(end - p);
    if (l > 0 && p[l - 1] == '\r') l--;
    if (l > nl && strncmp(p, name, nl) == 0 && p[nl] == '|') {
      rec = p;
      len = l;
      return true;
    }
    p = *end ? end + 1 : end;
  }
  return false;
}

bool parsePositionRecord(const char *rec, size_t len, float *angles, size_t n, float *grip) {
  const char *p = rec, *end = rec + len;
  for (int bars = 0; bars < 2; bars++) {  // név| mappa|
    while (p < end && *p != '|') p++;
    if (p >= end) return false;
    p++;
  }
  char buf[160];
  const size_t l = static_cast<size_t>(end - p);
  if (l == 0 || l >= sizeof buf) return false;
  memcpy(buf, p, l);
  buf[l] = 0;
  char *s = buf;
  for (size_t i = 0; i < n; i++) {
    char *e;
    const double d = strtod(s, &e);
    if (e == s) return false;
    if (!(d > -1e6 && d < 1e6)) return false;
    angles[i] = static_cast<float>(d);
    s = e;
    if (i + 1 < n) {
      if (*s != ',') return false;
      s++;
    }
  }
  if (grip) *grip = -1.0f;
  if (*s == 0) return true;
  if (!grip || *s != ',') return false;
  s++;
  char *e;
  const double g = strtod(s, &e);
  if (e == s || *e || !(g >= 0 && g <= 100)) return false;
  *grip = static_cast<float>(g);
  return true;
}

int parseSequenceRecord(const char *rec, size_t len, const char *positionsText, size_t nJoints, SeqStep *out,
                        size_t maxSteps, const char *&err) {
  if (nJoints > SEQ_MAX_JOINTS) { err = "túl sok ízület"; return -1; }
  const char *p = rec, *end = rec + len;
  while (p < end && *p != '|') p++;
  if (p >= end) { err = "hibás szekvencia"; return -1; }
  p++;
  int n = 0;
  while (p < end) {
    const char *stepEnd = p;
    while (stepEnd < end && *stepEnd != ';') stepEnd++;
    if (stepEnd > p) {
      if (static_cast<size_t>(n) >= maxSteps) { err = "túl sok lépés"; return -1; }
      const char *c1 = p;
      while (c1 < stepEnd && *c1 != ':') c1++;
      const char *c2 = c1 < stepEnd ? c1 + 1 : c1;
      while (c2 < stepEnd && *c2 != ':') c2++;
      if (c1 >= stepEnd || c2 >= stepEnd) { err = "hibás lépés"; return -1; }
      const char *c3 = c2 + 1;
      while (c3 < stepEnd && *c3 != ':') c3++;
      char pname[40], num[16];
      const size_t pl = static_cast<size_t>(c1 - p);
      if (pl == 0 || pl >= sizeof pname) { err = "hibás pozíciónév"; return -1; }
      memcpy(pname, p, pl);
      pname[pl] = 0;
      SeqStep st{};
      const char *prec;
      size_t plen;
      if (!findRecord(positionsText, pname, prec, plen) || !parsePositionRecord(prec, plen, st.a, nJoints, &st.grip)) {
        err = "ismeretlen pozíció";
        return -1;
      }
      size_t nl = static_cast<size_t>(c2 - (c1 + 1));
      if (nl == 0 || nl >= sizeof num) { err = "hibás sebesség"; return -1; }
      memcpy(num, c1 + 1, nl);
      num[nl] = 0;
      char *e;
      const double dps = strtod(num, &e);
      if (*e || dps < 1 || dps > 360) { err = "a sebesség 1-360 °/s"; return -1; }
      st.dps = static_cast<float>(dps);
      nl = static_cast<size_t>(c3 - (c2 + 1));
      if (nl == 0 || nl >= sizeof num) { err = "hibás szünet"; return -1; }
      memcpy(num, c2 + 1, nl);
      num[nl] = 0;
      const long pause = strtol(num, &e, 10);
      if (*e || pause < 0 || pause > 60000) { err = "a szünet 0-60000 ms"; return -1; }
      st.pauseMs = static_cast<uint32_t>(pause);
      if (c3 < stepEnd) {
        nl = static_cast<size_t>(stepEnd - (c3 + 1));
        if (nl == 0 || nl >= sizeof num) { err = "hibás simítás"; return -1; }
        memcpy(num, c3 + 1, nl);
        num[nl] = 0;
        const double b = strtod(num, &e);
        if (*e || !(b >= 0 && b <= 90)) { err = "a simítás 0-90°"; return -1; }
        st.blend = static_cast<float>(b);
      }
      out[n++] = st;
    }
    p = stepEnd < end ? stepEnd + 1 : end;
  }
  if (n == 0) { err = "üres szekvencia"; return -1; }
  return n;
}
