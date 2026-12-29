#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "sequence.h"

int main() {
  const char *pos =
      "Home|Alap|0.00,0.00,0.00,0.00,0.00,0.00\n"
      "Fel veszem|Munka|10.50,-20.00,30.00,0.00,5.25,-90.00\r\n"
      "Le|Munka|1,2,3,4,5,6\n";

  const char *rec;
  size_t len;
  assert(findRecord(pos, "Home", rec, len) && len == strlen("Home|Alap|0.00,0.00,0.00,0.00,0.00,0.00"));
  assert(findRecord(pos, "Fel veszem", rec, len));
  assert(!findRecord(pos, "Fel", rec, len));      // csak teljes név egyezik
  assert(!findRecord(pos, "Ismeretlen", rec, len));
  assert(!findRecord(pos, "", rec, len));

  float a[6];
  assert(findRecord(pos, "Fel veszem", rec, len) && parsePositionRecord(rec, len, a, 6));
  assert(fabsf(a[0] - 10.5f) < 1e-6f && fabsf(a[1] + 20.0f) < 1e-6f && fabsf(a[4] - 5.25f) < 1e-6f && fabsf(a[5] + 90.0f) < 1e-6f);
  assert(!parsePositionRecord(rec, len, a, 7));  // kevés szám
  assert(findRecord(pos, "Le", rec, len) && parsePositionRecord(rec, len, a, 6) && a[5] == 6.0f);
  assert(!parsePositionRecord(rec, len, a, 5));  // felesleges szám

  {  // simítás (4. mező)
    const char *sq = "S|Home:20:0:15;Fel veszem:30:100;Le:10:0:2.5\nB1|Home:20:0:-1\nB2|Home:20:0:91\nB3|Home:20:0:\nB4|Home:20:0:x\n";
    SeqStep st[4];
    const char *er = "";
    const char *r;
    size_t l;
    assert(findRecord(sq, "S", r, l) && parseSequenceRecord(r, l, pos, 6, st, 4, er) == 3);
    assert(st[0].blend == 15.0f && st[1].blend == 0.0f && fabsf(st[2].blend - 2.5f) < 1e-6f && st[0].pauseMs == 0 && st[1].pauseMs == 100);
    for (const char *nm : {"B1", "B2", "B3", "B4"}) assert(findRecord(sq, nm, r, l) && parseSequenceRecord(r, l, pos, 6, st, 4, er) == -1);
  }
  const char *seq =
      "Korbe|Home:20:500;Fel veszem:30:0;Le:15.5:1200\n"
      "Rossz|Home:20:500;Nincs:30:0\n"
      "Gyors|Home:999:0\n"
      "Ures|\n";
  SeqStep st[SEQ_MAX_STEPS];
  const char *err = "";
  assert(findRecord(seq, "Korbe", rec, len));
  int n = parseSequenceRecord(rec, len, pos, 6, st, SEQ_MAX_STEPS, err);
  assert(n == 3);
  assert(st[0].dps == 20.0f && st[0].pauseMs == 500 && st[0].a[0] == 0.0f);
  assert(st[1].dps == 30.0f && st[1].pauseMs == 0 && fabsf(st[1].a[0] - 10.5f) < 1e-6f);
  assert(fabsf(st[2].dps - 15.5f) < 1e-6f && st[2].pauseMs == 1200 && st[2].a[2] == 3.0f);

  assert(findRecord(seq, "Rossz", rec, len));
  assert(parseSequenceRecord(rec, len, pos, 6, st, SEQ_MAX_STEPS, err) == -1);
  assert(findRecord(seq, "Gyors", rec, len));
  assert(parseSequenceRecord(rec, len, pos, 6, st, SEQ_MAX_STEPS, err) == -1);
  assert(findRecord(seq, "Ures", rec, len));
  assert(parseSequenceRecord(rec, len, pos, 6, st, SEQ_MAX_STEPS, err) == -1);
  assert(findRecord(seq, "Korbe", rec, len));
  assert(parseSequenceRecord(rec, len, pos, 6, st, 2, err) == -1);   // több lépés, mint a hely


  // markoló a pozícióban
  const char *pg = "Fog|Munka|1,2,3,4,5,6,0\nNyit|Munka|1,2,3,4,5,6,100\nSemmi|Munka|1,2,3,4,5,6\nRossz|Munka|1,2,3,4,5,6,101\nRossz2|Munka|1,2,3,4,5,6,7,8\n";
  float g = 5;
  assert(findRecord(pg, "Fog", rec, len) && parsePositionRecord(rec, len, a, 6, &g) && g == 0.0f);
  assert(findRecord(pg, "Nyit", rec, len) && parsePositionRecord(rec, len, a, 6, &g) && g == 100.0f);
  assert(findRecord(pg, "Semmi", rec, len) && parsePositionRecord(rec, len, a, 6, &g) && g == -1.0f);
  assert(findRecord(pg, "Rossz", rec, len) && !parsePositionRecord(rec, len, a, 6, &g));
  assert(findRecord(pg, "Rossz2", rec, len) && !parsePositionRecord(rec, len, a, 6, &g));
  assert(findRecord(pg, "Fog", rec, len) && !parsePositionRecord(rec, len, a, 6));  // grip nélkül a 7. szám hiba
  const char *sq = "Fogas|Semmi:20:0;Fog:20:800;Nyit:20:300\n";
  assert(findRecord(sq, "Fogas", rec, len));
  n = parseSequenceRecord(rec, len, pg, 6, st, SEQ_MAX_STEPS, err);
  assert(n == 3 && st[0].grip == -1.0f && st[1].grip == 0.0f && st[2].grip == 100.0f);

  std::puts("OK");
}
