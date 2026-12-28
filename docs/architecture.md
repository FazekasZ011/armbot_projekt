# Programterv

## Rétegek (agy)
    PC / ROS 2 / Webots
          | USB Serial (később WiFi): "J1 45.0", "GRIP 90"
    [command]   parancsértelmező
    [motion]    fok <-> enkóderimpulzus, áttétel, határok, szinkron
    [device]    tengely / gripper állapot, időtúllépés
    [protocol]  RobotCan: keretek (hardverfüggetlen, PC-n tesztelhető)
    [transport] TWAI: küldés, fogadás, bus-off helyreállítás

Egy réteg csak az alatta lévőt hívja. A protokollréteg nem ismeri az Arduinót.

## Alapelvek
- Nem blokkoló ciklus: nincs `delay()` a vezérlésben, `millis()` alapú ütemezés.
- Minden kérésnek van időtúllépése; 3 kimaradt válasz = a tengely offline.
- Indításkor nincs mozgás. Mozgás csak explicit parancsra.
- Konfiguráció (lábak, ID-k, áttételek, határok) egy helyen.

## Biztonság (a mozgás bevezetése előtt)
- Fizikai vészleállító, amely a motorok tápját bontja (a CAN parancs nem helyettesíti).
- Letiltott vagy tápmentes motornál a kar leeshet: támaszd alá.
- Szoftveres tengelyhatárok, referenciafelvétel, heartbeat-védelem a motorokon.

## Kinematikai megjegyzés
5 motor + gripper = 5 szabadsági fok a szerszám helyzetére (a fogó nyitása nem számít bele).
Tetszőleges pozíció ÉS orientáció eléréséhez 6 forgó tengely kell. A ROS 2 modellben ezt
már most el kell dönteni; a 6-os CAN ID ezért szabadon marad.

## Ütemterv
| Verzió | Tartalom |
|---|---|
| v0.3 | `brain`: parancsnyelv, WiFi, weboldal, flash-konfig, OTA |
| v0.4 | Gripper firmware (szervó, INA219), a weboldalon is |
| v0.5 | ROS 2 híd (PC-n), URDF, kinematika, pályatervezés |
| v0.6 | Inverz kinematika, lineáris mozgás, derékszögű jog (kész); weboldal: valós idejű 3D modell, pályák |

## Mechanika: Sweep Dynamics Armold
- 6 tengely, 750 g teher, 475 mm kinyúlás, 24 V / 10 A, 6 db NEMA17 motor (23 mm, 37,5 mm, 60 mm hosszú).
- 26:1 cikloid hajtás ízületenként (MK8-tól; MK7: 20:1). A gyártó szerint hátrameghajtható, ezért
  a letiltott vagy tápmentes kar leesik: mindig támaszd alá, a vészstop ezt nem akadályozza meg.
- A határok és sebességek (`firmware/axis_test/config.h`) induló becslések, a gyártó nem adott ilyet.
