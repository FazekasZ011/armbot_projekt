# Kinematika (Armold)

A modellt a Sweep Sync virtuális módjában mért 15 pózból illesztettük (13 az illesztéshez, 2 ellenőrzéshez).
A nem illesztett pózokat 0,06 mm / 0,04 fok alatt találja el; a regressziós tesztek: `tests/test_kinematics.cpp`
(C++) és `tests/page/page.test.js` (a weboldal JavaScript-je ugyanazt a modellt használja).

## Koordinátarendszer
Origó a talp alján, a J1 tengelyén. Z felfelé. Szögek fokban, hosszak mm-ben.
Euler-szögek: R = Rz(RZ) · Ry(RY) · Rx(RX), a Sweep Sync kijelzésével egyezően.

## Tengelyek nullhelyzetben (pozitív szög = jobbkéz-szabály a tengelyirány körül)
| Ízület | Irány | A tengely egy pontja (mm) |
|---|---|---|
| J1 | +Z | (0, 0, 0) |
| J2 | −Y | (0, 0, 118,5) |
| J3 | +Y | (0, 0, 280,5) |
| J4 | −Y | (0, 0, 442,5) |
| J5 | +Z | (0, −70, 442,5) |
| J6 | +Y | (0, 25,9, 581,5) |

Szerszámközép nullhelyzetben: (0, 25,9, 581,5), állása Rx(−90°) (RX −90, RY 0, RZ 0).

## Következmények
- A J2, J3, J4 tengelye között 162 mm a távolság; a J4 és J6 tengelye párhuzamos (mindkettő Y irányú), 139 mm-rel eltolva
  a J5 függőleges tengelye mentén. A csukló **nem gömbcsukló**, ezért az inverz kinematika numerikus (iteratív) lesz.
- A pozitív irányok a Sweep Sync konvenciója. A fizikai karon az első `jog` próbánál ellenőrizendő, és az `invert` igazítja.

## Adatfolyam
- A firmware a modellt `kin` üzenetben küldi a böngészőnek (`cfg?` válaszaként), a TCP-t pedig minden állapotüzenetben (`tcp`).
- A böngésző ugyanabból a modellből rajzolja a drótvázas 3D nézetet.
- `tests/kin_expected.json`: a `kin` üzenet elvárt tartalma.
