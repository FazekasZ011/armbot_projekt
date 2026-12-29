#pragma once
#include <stddef.h>
#include <stdint.h>

// Tárolási formátum (a böngésző írja, az ESP olvassa; a nevekben nem lehet | ; : , és sortörés):
//   positions: "nev|mappa|a1,a2,...,aN[,g]" soronként; g (nem kötelező) a markoló nyitása 0..100 %
//   sequences: "nev|pozicio:fok/s:szunet_ms[:simitas_fok];..." soronként (a simítás nem kötelező, 0..90 °)
constexpr size_t SEQ_MAX_JOINTS = 8;
constexpr size_t SEQ_MAX_STEPS = 16;

struct SeqStep {
  float a[SEQ_MAX_JOINTS];
  float dps;
  uint32_t pauseMs;
  float blend;  // simítás (fok): ha > 0, 0 szünettel és markoló nélkül a következő lépés ennyi fokra a céltól már elindul; 0 = pontos megállás
  float grip;  // markoló nyitása % a lépés pozíciójának elérésekor; -1 = nem változik
};

// A "name|" kezdetű sort keresi; rec a sor eleje, len a hossza (sortörés nélkül).
bool findRecord(const char *text, const char *name, const char *&rec, size_t &len);

// A pozíció sor szögeit olvassa (az első két mező: név, mappa). n darab szöget vár.
// grip (ha nem null): a nem kötelező (n+1.) érték 0..100, vagy -1, ha nincs. Null esetén a felesleges szám hiba.
bool parsePositionRecord(const char *rec, size_t len, float *angles, size_t n, float *grip = nullptr);

// Visszatér a lépések számával, vagy -1 hibánál (err = rövid üzenet).
int parseSequenceRecord(const char *rec, size_t len, const char *positionsText, size_t nJoints, SeqStep *out,
                        size_t maxSteps, const char *&err);
