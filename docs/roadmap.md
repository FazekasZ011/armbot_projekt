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
| v0.5 | Előre kinematika (Sweep Sync pózokra illesztve), TCP kijelzés, 3D drótváz, referenciafelvétel (`ref`) | 🟡 |
| v0.6 | Inverz kinematika, `movel` / `jogl`, derékszögű jog (WASD/Q/E/R/F), pálya-előellenőrzés | 🟡 |

## Következő lépések (javasolt sorrend)
| Verzió | Tartalom | Kilépési feltétel |
|---|---|---|
| v0.7 | **Hardveres igazolás**: mind a 6 ízület irány, határ, referencia; a TCP kijelzés egyezik a fizikai karral; `jogl` / `movel` kis lépéssel | `docs/commissioning.md` összes pontja kipróbálva, `docs/joints.md` kitöltve |
| v0.8 | **Mozgásminőség**: folytonos jog (billentyű nyomva tartva), sima átmenet szekvencia-lépések között, indulási/leállási rámpa, `LIN_*` hangolás | rángatásmentes mozgás a teljes munkatérben |
| v0.9 | **Weboldal csiszolás**: ízületi határok a csúszkákon, pozíció/lépés átnevezés és sorrend, mobil elrendezés, kalibrációs varázsló | a napi használat egy oldalról, parancssor nélkül |
| v0.10 | **Gripper**: külön CAN csomópont (ID 10, ESP32-C3 SuperMini, VP230, INA219, MG90S), firmware + csúszka + áramfigyelés (tárgy-érzékelés) | fogás/elengedés a weboldalról, a busz 6+1 csomóponttal stabil |
| v1.0 | **Stabil kiadás**: hibakezelés (bus-off, kábelszakadás), dokumentáció, `main` = hardveren igazolt | 1 órás próbaüzem hiba nélkül |
| v1.1 | **ROS 2 híd** (PC-n, ugyanaz a parancsnyelv), URDF a kinematikai modellből, RViz | ROS-ból `movel` / `movej` fut |
| v1.2 | Pályatervezés, ütközés-ellenőrzés (munkatér-határok: asztalsík, tiltott zónák), Webots/MoveIt | tervezett pálya végrehajtása |

## Ismert nyitott kérdések
- Igazolt: a J2-J4 tengelytávolság 330 mm (STEP). Még mérendő: J4-J6 (145 mm) és a markoló TCP-eltolása a J6 tengelytől.
- A `jogl` irányok és a Sweep Sync előjelei egyeznek-e a fizikai karral (v0.7).
- A motor 0xF5 parancsának viselkedése 40 Hz-es folyamatos újracélzásnál (rángás? gyorsulás-beállítás) (v0.7 / v0.8).
- A tápkimaradáskor elvesző motor-nullpont: marad a kézi referenciafelvétel, amíg nincs végállás-érzékelő.
- A gyártói STEP/STL nem kerülhet nyilvános repóba (licenc).
