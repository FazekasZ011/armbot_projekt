# Ütemterv és mérföldkövek

Állapotjelölés: ✅ kész és hardveren kipróbált · 🟡 kész, hardveren még nem tesztelt · ⬜ tervezett.
Minden mérföldkő végén: tesztek zöldek, `CHANGELOG.md` bejegyzés, commit + push, a `docs/commissioning.md` megfelelő pontjai kipróbálva.

## Elkészült
| Verzió | Tartalom | Állapot |
|---|---|---|
| v0.1 | Egy motor CAN-on: nyers lekérdezés (`can_test`), MKS protokoll | ✅ |
| v0.2 | `Axis` osztály (szög, enable, nullázás, határok, stop), `axis_test`, 6 tengely, kézi határ-tanítás | ✅ |
| v0.3 | `brain`: parancsnyelv (soros + WebSocket), WiFi (hotspot / WPA2), weboldal, flash-konfig, OTA | ✅ (egy ízületen) |
| v0.4 | Virtual / Physical mód, csúszkák, mentett pozíciók mappákkal, szekvenciák az ESP-n | 🟡 |
| v0.5 | Előre kinematika, TCP kijelzés, referenciafelvétel (`ref`) | 🟡 |
| v0.6 | Inverz kinematika, `movel` / `jogl`, derékszögű jog (WASD/Q/E/R/F), pálya-előellenőrzés; kinematika a gyártói STEP-ből (J2-J4 = 330 mm igazolva); valódi STEP-alapú 3D nézet (WebGL, a háló az ESP flash-én) | 🟡 |
| v0.10 | **Gripper**: külön CAN csomópont (ID 10), firmware, csúszka a weboldalon, áramfigyelés (tárgy-érzékelés), túláram-védelem; `docs/gripper.md` | 🟡 |

## Következő lépések (javasolt sorrend)
| Verzió | Tartalom | Kilépési feltétel |
|---|---|---|
| v0.7 | **Hardveres igazolás**: mind a 6 ízület irány, határ, referencia; a TCP kijelzés egyezik a fizikai karral; `jogl` / `movel` kis lépéssel | `docs/commissioning.md` összes pontja kipróbálva, `docs/joints.md` kitöltve |
| v0.8 ✅ (v0.12.0 S-görbe, v0.13.0 folyamatos jog + simítás; hardveren ellenőrizendő) | **Mozgásminőség**: folytonos jog (billentyű nyomva tartva), sima átmenet szekvencia-lépések között, indulási/leállási rámpa, `LIN_*` hangolás | rángatásmentes mozgás a teljes munkatérben |
| v0.9 ✅ (v0.11.0 firmware) | **Weboldal csiszolás**: ízületi határok a csúszkákon, pozíció/lépés átnevezés és sorrend, mobil elrendezés, kalibrációs varázsló | a napi használat egy oldalról, parancssor nélkül |
| v0.10.1 | Gripper a pozíciókban és szekvenciákban (nyitás mentése, lépés közbeni mozgatás) | 🟡 |
| v0.10.2 ✅ | A markoló animálása a 3D modellen (ujjak külön hálóként) | a modell követi a markoló állapotát |
| v1.0 | **Stabil kiadás**: hibakezelés (bus-off, kábelszakadás), dokumentáció, `main` = hardveren igazolt | 1 órás próbaüzem hiba nélkül |
| v1.1 | **ROS 2 híd** (PC-n, ugyanaz a parancsnyelv), URDF a kinematikai modellből, RViz | ROS-ból `movel` / `movej` fut |
| v1.2 | Pályatervezés, ütközés-ellenőrzés (munkatér-határok: asztalsík, tiltott zónák), Webots/MoveIt | tervezett pálya végrehajtása |

## Ismert nyitott kérdések
- Igazolt: a J2-J4 tengelytávolság 330 mm (STEP). Még mérendő: J4-J6 (145 mm) és a markoló TCP-eltolása a J6 tengelytől.
- A `jogl` irányok és a Sweep Sync előjelei egyeznek-e a fizikai karral (v0.7).
- A motor 0xF5 parancsának viselkedése 40 Hz-es folyamatos újracélzásnál (rángás? gyorsulás-beállítás) (v0.7 / v0.8).
- A tápkimaradáskor elvesző motor-nullpont: marad a kézi referenciafelvétel, amíg nincs végállás-érzékelő.
- A gyártói STEP/STL és a belőle készült háló nem kerülhet nyilvános repóba (licenc).
- Hardveres figyelnivalók: az MKS 0xF5 folyamatos újracélzása 40 Hz-en (tartalék: sebesség mód 0xF6), motoráram/tartónyomaték ízületenként, az MKS saját homing parancsa (0x90/0x91?) még nem ellenőrzött.
