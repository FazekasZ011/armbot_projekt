# Kinematika (Armold)

Az alap (CAD) profil a gyártó teljes STEP-modelljéből készült: a csapágyak és a motorok tengelyeit olvastuk ki, és a Sweep Sync
koordinátarendszerébe forgattuk. A J2-J4 tengelytávolságot (330 mm) a valódi karon megmértük, ez a STEP-pel egyezik (a Sweep
Sync kijelzéséből illesztett modell 324 mm-t adott, tehát az nem a valódi méretet írja le).

A korábbi, a Sweep Sync virtuális módjában mért 15 pózból illesztett modell megmaradt `KinProfile::SWEEP` néven, csak regressziós
teszthez (`tests/test_kinematics.cpp`). A weboldal JavaScript-je a firmware `kin` üzenetét használja (`tests/page/page.test.js`).

## Méretek: STEP és Sweep Sync (mm)
| | STEP (CAD) | Sweep-illesztés |
|---|---|---|
| J2 magasság | 130 | 118,5 |
| J3 magasság | 295 | 280,5 |
| J4 magasság | 460 | 442,5 |
| J5 oldaleltolás | 71,2 | 70,0 |
| J6 magasság | 605 | 581,5 |
A STEP szerint J2 és J3, valamint J3 és J4 között 165 mm van, J4 és J6 között 145 mm. Igazolt: J2-J4 = 330 mm. A J4-J6 és az
egyéb méretek a STEP-ből valók, a fizikai mérésük még nyitott. A TCP (95,9 mm a J5 tengelytől a J6 tengely mentén) a Sweep
Sync értéke. A 3D modellben a Micro Gripper MK II úgy ül a J6 peremén, hogy az ujjak tapadófelületének közepe erre a pontra esik (1 mm-en belül), így a TCP nem változott. A valódi markolóval egy mérés még finomíthatja.

## Koordinátarendszer
Origó a talp alján, a J1 tengelyén. Z felfelé. Szögek fokban, hosszak mm-ben.
Euler-szögek: R = Rz(RZ) · Ry(RY) · Rx(RX), a Sweep Sync kijelzésével egyezően.

## Tengelyek nullhelyzetben (pozitív szög = jobbkéz-szabály a tengelyirány körül)
| Ízület | Irány | A tengely egy pontja (mm) |
|---|---|---|
| J1 | +Z | (0, 0, 0) |
| J2 | −Y | (0, 0, 130) |
| J3 | +Y | (0, 0, 295) |
| J4 | −Y | (0, 0, 460) |
| J5 | +Z | (0, −71,2, 460) |
| J6 | +Y | (0, 24,7, 605) |

Szerszámközép nullhelyzetben: (0, 24,7, 605), állása Rx(−90°) (RX −90, RY 0, RZ 0).

## Következmények
- A J2, J3, J4 tengelye között 165-165 mm a távolság; a J4 és J6 tengelye párhuzamos (mindkettő Y irányú), 145 mm-rel eltolva
  a J5 függőleges tengelye mentén. A csukló **nem gömbcsukló**, ezért az inverz kinematika numerikus (iteratív) lesz.
- A pozitív irányok a Sweep Sync konvenciója. A fizikai karon az első `jog` próbánál ellenőrizendő, és az `invert` igazítja.

## Inverz kinematika és lineáris mozgás (v0.6)
- `kin::inverse`: csillapított legkisebb négyzetek (Jacobi a csavartengelyekből, a szöghiba 100 mm/rad-dal skálázva),
  lépéskorlát 0,25 rad, az ízületi határokon álló, kifelé induló ízületeket befagyasztja. Siker: hiba < 0,02 mm és < 0,02 fok.
- Jó kezdőtipp (az előző pálya-pont) mellett 2-3 iteráció elég; távoli tippről (pl. nullhelyzetből) a próbák ~76%-ában talál megoldást
  (lokális minimum lehetséges), ezért a pálya mindig az aktuális szögekből indul, és a követés tick-enként az előző megoldásból.
- `LinearPath`: trapéz profil, a helyzet lineáris, az állás slerp. A hosszabb idő (mm vagy a forgásból átszámolt) dönt.
- Szingularitások: kinyújtott könyök (J3 ≈ 0 a hatótáv szélén), J5 ≈ 0 (J4 és J6 egy vonalba kerül). Ott az ízületi ugrás
  nagy lenne: az indulás előtti ellenőrzés (40 fok / minta) és a futás közbeni korlát (`LIN_MAX_JUMP_DEG`) megállítja.
- Beállítások: `firmware/brain/config.h` (`LIN_*`). A `jogl` nem folytonos: minden lépés új pálya a pillanatnyi állásból, gyorsítással és fékezéssel.

## Adatfolyam
- A firmware a modellt `kin` üzenetben küldi a böngészőnek (`cfg?` válaszaként), a TCP-t pedig minden állapotüzenetben (`tcp`).
- A böngésző ugyanabból a modellből rajzolja a drótvázas 3D nézetet.
- `tests/kin_expected.json`: a `kin` üzenet elvárt tartalma.
