# CAN protokoll

500 kbps, 11 bites (standard) keretek. Forrás: MKS SERVO42D/57D CAN User Manual V1.0.9
(github.com/makerbase-motor/MKS-SERVO42D-57D). A többbájtos értékek MSB elöl.

## ID-k
| ID | Eszköz |
|---|---|
| 0 | broadcast (nincs válasz) |
| 1-5 | SERVO42D tengelyek |
| 6 | fenntartva (6. tengely) |
| 10 | gripper (saját firmware) |

## Keret
`[kód] [adat...] [CRC]`, ahol `CRC = (ID + kód + adatok) & 0xFF`.
A motor ugyanazzal az ID-val válaszol.

| Kód | Funkció | Válasz adata |
|---|---|---|
| 0x31 | összegzett enkóder | int48, 16384 / motorfordulat |
| 0x3A | enable állapot | 0 / 1 |
| 0xF1 | futási állapot | 0 hiba, 1 áll, 2 gyorsul, 3 lassul, 4 teljes sebesség, 5 homing, 6 kalibráció |
| 0xF3 | enable (1) / disable (0) | 1 siker |
| 0xF7 | vészleállítás | 0 sikertelen |
| 0x92 | nullpont beállítása a jelenlegi helyzetre | 1 siker |
| 0xF5 | abszolút mozgás: `speed(2) acc(1) axis(int24)` | 0 hiba, 1 indul, 2 kész, 3 végállás |

Az `axis` egysége a 0x31 enkóderérték (16384 / motorfordulat). `speed = 0` lassú leállítást jelent
az `acc` gyorsulással. A 0xF5 kérésre előbb az `1` (indul), a mozgás végén (ha a `CanRSP` be van
kapcsolva) egy második, `2` (kész) válasz érkezik. Gyorsulás: 1 RPM-lépés = (256 - acc) * 50 us.
Broadcast (ID 0) kérésre nem jön válasz.

## Gripper (ID 10)
Ugyanaz a keretforma (`[kód][adat...][CRC]`, CRC = (ID + kód + adatok) & 0xFF), de saját kódok. Minden kérésre (a broadcast kivételével)
a gripper a **0x11 állapotkerettel** válaszol. A broadcast vészstop (ID 0, 0xF7) a grippernél megállítja és tartja a servót.

| Kód | Kérés adata | Funkció |
|---|---|---|
| 0x10 MOVE | `pos(1)` `speed(1)` `limit(2)` | pos: 0 zárt .. 100 nyitott; speed %/s (0 = alap 80); limit mA (0 = alap 450), a tárgy-érzékelés áramkorlátja |
| 0x11 STATUS | nincs | állapot lekérdezése |
| 0x12 SETUP | `usOpen(2)` `usClose(2)` | servo-impulzus a végállásokhoz (500-2500 µs), mentve a csomóponton |
| 0x13 RELEASE | nincs | a servo elengedése (nincs tartás) |
| 0xF7 STOP | nincs | megáll és tart |

Állapotválasz (0x11): `pos(1)` `target(1)` `mA(2)` `flags(1)`. Flagek: 1 mozog, 2 tárgy (zárás közben az áram a korlát fölött maradt, a markoló megállt és tart),
4 túláram (a servo el lett engedve), 8 elengedve, 16 nincs áramérzékelő (INA219).
A pozíció tervezett érték (a servónak nincs visszajelzése).
