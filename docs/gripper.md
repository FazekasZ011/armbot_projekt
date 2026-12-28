# Gripper csomópont (v0.10)

Külön CAN csomópont, ID 10: ESP32-C3 SuperMini + VP230 + INA219 + MG90S servo. A firmware: `firmware/gripper`.
A protokoll a `docs/can-protocol.md`-ben van. A vezérlő logika (`GripperCtl`) hardverfüggetlen és PC-n tesztelt (`tests/test_gripper.cpp`).

## Bekötés (alap, `firmware/gripper/config.h`)
| Jel | Láb |
|---|---|
| VP230 TXD / RXD | GPIO4 / GPIO5 |
| Servo jel | GPIO3 |
| INA219 SDA / SCL | GPIO6 / GPIO7 |

Ha másképp kötötted, a `config.h`-ban írd át. Az INA219 a servo tápvezetékében van **sorosan** (VIN+ a buck felől, VIN- a servo felé), a GND közös.
A söntellenállás alapértéke 100 mOhm (`SHUNT_MOHM`), ellenőrizd a modulodon. CAN: 120 ohm lezárás a gripper csomópontnál (és az agynál).

## Működés
- Induláskor a servo **nincs hajtva** (nincs impulzus). Az első mozgásparancs kapcsolja be, nyitott (100%) kiindulást feltételezve, mert a servónak nincs visszajelzése.
- 0 = zárt, 100 = nyitott. A servo-impulzus a nyitott és zárt végállás között lineáris (alap 1900 / 1100 µs, `gripcfg`-gal állítható és mentődik).
- **Tárgy-érzékelés:** zárás közben, az indítási áramlökés (200 ms) után, ha az áram 120 ms-nál tovább az áramkorlát (alap 450 mA) fölött van, a markoló megáll és tartja a helyzetet (flag: tárgy). Nyitás közben nincs érzékelés.
- **Túláram-védelem:** 900 mA fölött 300 ms-nál tovább a servo elengedődik (flag: túláram). Új mozgásparancs törli.
- Ha az INA219 nem válaszol, a védelmek nem működnek, ezt jelzi a flag (16) és a log.

## Üzembe helyezés (asztalon, a karra szerelés előtt)
1. Töltsd fel a `firmware/gripper` sketchet (ESP32-C3, CDC on boot) USB-n.
2. Soros monitor (115200): `open`, `close`, `g 50`, `stop`, `rel`, `setup <us nyitott> <us zárt>`. Közben a monitor 0,5 s-onként kiírja az állapotot és az áramot.
3. Végállások: kis lépésekkel (`setup 1900 1100` és `g 0` / `g 100`) keresd meg a mechanikus végállást, a servo ne feszüljön az ütközőnek. Az áram ilyenkor megugrik.
4. Áramkorlát: fogj meg egy tárgyat (`g 0 60 450`). Ha nem érzékeli, vagy üresen is "tárgyat" jelez, állítsd a korlátot (a harmadik paraméter, mA) a mért áramhoz.
5. Kösd a buszra az agyhoz. A weboldalon a Markoló kártya megmutatja az állapotot. Physical módban a mozgáshoz ARM kell.

## Ismert korlátok
- A pozíció tervezett érték, nem mért. Tárgy fogásakor a tényleges ujjállás eltér a kijelzettől.
- A 3D modellen a markoló nem mozog (a háló egy darab).

## Markoló a pozíciókban és szekvenciákban (v0.10.1)
- Pozíció mentésekor a **markoló állapota is** jelölőnégyzettel a pozíció a markoló aktuális célját (0-100%) is eltárolja. A tárolási formátum: `nev|mappa|a1,...,a6,g` (a `g` nem kötelező, a régi pozíciók változatlanul működnek).
- A **Go** gomb a kart a pozícióra viszi, és ha van mentett markolóérték, azt is elküldi.
- **Szekvenciában** a lépés pozíciójának elérésekor a markoló is mozdul (alap sebesség és áramkorlát). A következő lépés megvárja, amíg a markoló célba ér (legfeljebb 6 s), a lépés szünete közben is. Ha a markoló offline vagy nem válaszol, a szekvencia leáll.
- Pick-and-place minta: `Fölé` (nyitva) → `Le` (nyitva) → `Fog` (ugyanaz a pozíció, markoló 0%, szünet 500 ms) → `Fölé` (zárva) → `Máshová` → `Elenged` (markoló 100%).
- A 3D modellen a markoló nem animált (a háló egy darab, az ujjak külön mozgatása későbbi feladat).
