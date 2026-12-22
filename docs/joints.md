# Ízületek

| Jel | CAN ID | Motor (hossz) | Áttétel | Irány (invert) | Min fok | Max fok | Max RPM | Állapot |
|---|---|---|---|---|---|---|---|---|
| J1 bázis | 1 | ? | 26 (MK?) | ? | ? | ? | 130 | ID kész, 10 fokos teszt rendben |
| J2 váll | 2 | ? | 26 | ? | ? | ? | 130 | ID nincs beállítva |
| J3 könyök | 3 | ? | 26 | ? | ? | ? | 130 | ID nincs beállítva |
| J4 csukló 1 | 4 | ? | 26 | ? | ? | ? | 200 | ID nincs beállítva |
| J5 csukló 2 | 5 | ? | 26 | ? | ? | ? | 200 | ID nincs beállítva |
| J6 csukló 3 | 6 | ? | 26 | ? | ? | ? | 200 | ID nincs beállítva |

A min/max értékeket a `config.h`-ban jelenleg becslés tölti ki, az `L` paranccsal tanított érték írja felül.

## Kinematikai méretek (mm, függőleges alaphelyzetben)
- Talp -> J2 tengely magassága: ?
- J2 -> J3: ?
- J3 -> csukló közepe (J4-J5-J6 metszéspontja): ?
- Csukló közepe -> TCP (gripper hegye): ?
- J4, J5, J6 tengelye egy pontban metszi egymást (gömbcsukló)? ?
