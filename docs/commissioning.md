# Üzembe helyezés ízületenként

Egyszerre **egy motor** legyen a buszon, a kar alátámasztva, a vészleállító a kézben.
A kijelzős menü nevei a SERVO42D kézikönyvéből valók (V1.0.9). Eredmény: `docs/joints.md` táblája és a `firmware/axis_test/config.h`.

## Egyszeri előkészítés (minden motorra, a kijelzőn)
- [ ] `Mode` = **SR_vFOC**
- [ ] `CanRate` = **500K**
- [ ] `CanID` = az ízület száma (1-6)
- [ ] `CanRSP` = engedélyezve, `CanCRC` = SUM-8
- [ ] `Ma` (munkaáram) a **motor adattáblájához** (gyári: 1600 mA; a lapos 23 mm-es motorokon ez túl sok lehet)
- [ ] `Hold Ma` ellenőrizve (tartóáram, a kar súlyától függ)
- [ ] `Cal` kalibráció, **terheletlen** tengellyel (a motor még nincs a hajtóműbe építve, vagy a kar nincs rajta)
- [ ] A lezáró jumpert (120 ohm) **ne** rakd fel a motoron

## Ízületi lépéssor (J1 ... J6, mindegyik külön)
1. **Kapcsolat**
   - [ ] `arduino-cli ... upload firmware/axis_test`, soros monitor 115200
   - [ ] `a N`, `s`: futási állapot 1; `p`: enkóderérték; `n`: enable állapot
2. **Nullázás** (az ízület függőleges alaphelyzetben, alátámasztva)
   - [ ] `1` (engedélyezés), `z` (nullpont), `p`: ~0 fok
3. **Irány és áttétel**
   - [ ] `v 30`, `m 10`: az ízület **valóban** 10 fokot fordul?
   - [ ] Pozitív irány = a tervezett irány? Ha nem: `invert = true` a `config.h`-ban
   - [ ] `m -10`, `m 0`: visszaáll a nullára
4. **Határok kézzel** (a kar alátámasztva!)
   - [ ] Előpróba: `0`, kézzel mozgatni, `p`: az érték követi a mozgást? (ha nem, az `L` nem használható)
   - [ ] `L`, kézzel a két végállásig, `L`: a kiírt sor bekerül a `config.h`-ba
   - [ ] `1` (újra engedélyezés)
5. **Mozgáspróba a határokon belül**
   - [ ] `m <min+5>` és `m <max-5>` lassan (`v 30`), hang és rezgés nélkül fut?
   - [ ] `t` (lassú stop) és `x` (vészstop) működik mozgás közben
6. **Rögzítés**
   - [ ] `docs/joints.md` sora kitöltve
   - [ ] `git add . && git commit -m "feat: J<N> uzembe helyezve" && git push`

## Derékszögű mozgás (v0.6, az összeállított karon)
- [ ] Virtual módban: `jogl x 5`, `jogl z 5`, `jogl rz 5`: a TCP kijelzés a várt irányba változik?
- [ ] Virtual módban: `movel` egy elérhető pontra, majd egy elérhetetlenre (a napló elutasítja)
- [ ] Physical, ref + ARM után: `jogl z 1 10` (1 mm, 10 mm/s), majd `jogl z -1 10`: a kar hangtalanul, egyenesen mozog?
- [ ] 5 mm, 10 mm lépések, majd `movel` rövid, lassú úton; mozgás közben `stop all` és `estop`
- [ ] Hosszabb úton nézd a sebességet: ha az ízületek rángatnak, csökkentsd a `LIN_MAX_JOINT_DPS` / `LIN_ACCEL` értéket

## Összeállított kar (miután mind a 6 ízület kész)
- [ ] Mind a 6 motor egy buszon, lezárás csak az agynál és a gripper csomópontnál
- [ ] `X` (broadcast vészstop) leállítja mind a hatot
- [ ] Minden tengelyen `s` és `p` válasz, majd egyenként `m 5`
- [ ] Fizikai vészleállító bekötve a motortáp elé, kipróbálva

## Gripper (v0.10)
- [ ] Gripper asztalon, USB-n: `open` / `close` / `g 50` mozgatja a servót, a végállások (`setup`) nem feszítik az ütközőt
- [ ] INA219 él: mozgás közben a soros monitor mA értéke változik; nincs "nincs aramerzekelo" üzenet
- [ ] Tárgy-érzékelés: tárgy fogásakor megáll és "tárgy" jelzés, üres zárásnál nincs téves jelzés (áramkorlát beállítva)
- [ ] Buszon: a weboldal Markoló kártyája online, a csúszka mozgatja, Physical módban ARM nélkül nem mozog
- [ ] Vészstop (Esc) megállítja a markolót is
