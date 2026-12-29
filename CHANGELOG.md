# Változások

## v0.10.2 (gripper csomópont)
- A soros napló nem ismétli a tartós jelzőket (tárgy/hiba/elengedve): mozgás közben 100 ms-onként ír pozíciót és áramot, egyébként csak változáskor, olvasható szöveggel.

## v0.13.0 – Folyamatos jog és simítás (roadmap v0.8, 2-3. rész)
- **Folyamatos jog:** az ízületi −/+ gombok és a derékszögű XYZ/RXYZ gombok rövid koppintásra lépnek, 0,25 s-nál hosszabb nyomásra folyamatosan mozognak (`jogv <ízület> <-1|0|1> [°/s]`, `jogvl <tengely> <-1|0|1> [mm/s]`). A böngésző 100 ms-onként újraküldi; ha 0,3 s-ig nem jön újra (vagy a kapcsolat megszakad), a kar lassan megáll. A billentyűk (W/A/S/D/Q/E/R/F) ugyanígy: koppintás = lépés, nyomva tartás = folyamatos. Az ízületi mozgás a határ előtt fékez, a derékszögű az IK-n át megy (lassul, ha egy ízület túl gyors lenne; megáll, ha a pont nem járható).
- **Simítás a szekvenciában:** a lépéseknél új "° simítás" mező (tárolva: `pozíció:fok/s:szünet:simítás`). Ha > 0, a szünet 0 és nincs markoló, a következő lépés a céltól ennyi fokra már elindul, megállás nélkül. Csak bekapcsolt sima (S-görbe) módban; a két szakasz elmozdulása összeadódik, a végpont pontos.
- Új `JointPath`, `CartJog` és `jogAdvance` (`libraries/RobotCan/src/motion.*`) PC-teszttel (`tests/test_motion.cpp`): végpont-pontosság, sebesség- és határbetartás, a sarok levágása, megállási út.
- Nincs hardveres teszt: Virtuális módban próbáld ki először.

## v0.12.0 – S-görbe (roadmap v0.8, 1. rész)
- Új `SCurve` osztály: jerk-korlátos sebességprofil (a gyorsulás nem ugrik), PC-teszttel (`tests/test_scurve.cpp`).
- `smooth 0|1` parancs és "sima mozgás (S-görbe)" jelölőnégyzet az Ízületi szögek kártyán (a böngésző megjegyzi és csatlakozáskor elküldi). Alapértelmezetten **ki**.
- Bekapcsolva: az Alaphelyzet, a `movej`, a mentett pozíciók, a szekvencia lépései és a `movel`/`jogl` S-görbe szerint mozognak. Az ízületi mozgásokat a brain 40 Hz-en, köztes célpontokkal küldi (nem az MKS saját trapéz profiljával). Az egyes ízületek csúszkája és a `move`/`jog` változatlan.
- Új beállítások a `config.h`-ban: `LIN_JERK`, `JOINT_ACC`, `JOINT_JERK`.
- Nincs hardveres teszt: előbb Virtuális módban próbáld ki.

## v0.11.3
- A kar kiemelő színe cián marad, csak a markoló ujjai neonsárgák.
- A "Tengelyek" gombbal a TCP koordináta-jele (pont és X/Y/Z nyilak) ki-be kapcsolható; a beállítást a böngésző megjegyzi.

## v0.11.1 – Markoló a 3D nézetben (roadmap v0.10.2)
- A Micro Gripper MK II STEP-ből készült háló: a két ujj és a fogaskerék a markoló állapotát követi (valós és virtuális).
- A régi gyártói markoló kikerült a hálóból. Új `armold_mesh.bin.gz` feltöltése kell a 3D modell kártyán.
- Nincs hardveres teszt: oldalteszt és headless Chromium képek.

## v0.11.0 – Web polish (roadmap v0.9)
- Az egész weboldal és az összes firmware-üzenet (log, hibák) magyar, ékezetesen (a parancsszavak angolok maradtak).
- Csúszkák: ízületi határok felirata, a határhoz közel (≤3°) sárga, a határon piros érték; ízületnevek (Talp, Váll, ...).
- Pozíciók: átnevezés (a szekvenciák lépései is átíródnak), sorrend ↑↓ mappán belül, mappa váltás, "Frissít" az aktuális pózra.
- Szekvenciák: sorrend, átnevezés, lépés másolása/mozgatása.
- Mobil elrendezés: nagyobb érintőfelületek, 2 ujjas nagyítás, függőleges húzás görget.
- Kalibrációs varázsló (8 lépés): fizikai mód, elérhetőség, referencia, ARM, irányellenőrzés ízületenként (fordítás), határtanítás.
- Nincs hardveres teszt: csak PC-teszt, oldalteszt és fordítás futott.

## v0.10.1 (hardveren még nem tesztelt)
- A gripper a CAN-buszon minden módban lekérdezett: a fejlécben új "Gripper: online/offline" jelzés a valódi állapotot mutatja Virtual módban is (a Markoló kártyán a pozíció szimulált, ezt kiírja)
- Pozíciók a markoló állapotát is tárolhatják (`nev|mappa|a1..a6,g`, nem kötelező; a régi adatok változatlanok); "markoló állapota is" jelölőnégyzet mentéskor, a Go gomb a markolót is mozgatja
- Szekvencia: a lépés pozíciójának elérésekor a markoló is mozdul, a következő lépés megvárja (max. 6 s); offline markolónál a szekvencia leáll
- Gripper firmware: induláskor I2C-scan, az INA219 címének automatikus felismerése (0x40-0x4F), hibánál lassú újrapróbálás (nincs hibaüzenet-áradat)

## v0.10.0 (hardveren még nem tesztelt)
- **Gripper csomópont** (`firmware/gripper`, ESP32-C3, CAN ID 10): MG90S servo, INA219 áramfigyelés, végállások a csomóponton mentve, soros tesztkonzol (`open`, `close`, `g`, `setup`)
- Új CAN protokoll a griphez (`docs/can-protocol.md`), hardverfüggetlen vezérlő (`GripperCtl`) és protokoll-réteg PC-s tesztekkel
- Tárgy-érzékelés (zárás közben áramkorlát miatti megállás, tartás) és túláram-védelem (servo elengedése)
- Brain: `grip <0-100|open|close> [%/s] [mA]`, `grip stop`, `grip release`, `gripcfg <us nyitott> <us zárt>`; Virtual módban szimulált markoló; a vészstop broadcastja a markolót is megállítja
- Weboldal: Markoló kártya (csúszka, Nyit/Zár/Megáll/Elenged, sebesség és áramkorlát, végállás-beállítás, állapotjelzés)
- Az állapot-JSON új `gr` mezőt kapott; CI fordítja és feltölti a gripper binárist is

## v0.6.3 (hardveren még nem tesztelt)
- Javítás: ha a lépésköz/sebesség mezőre kattintottál, a billentyűk (WASD/QE/RF) nem működtek, amíg máshová nem kattintottál. Most a választás után a mező elengedi a fókuszt, és lenyíló mellett is jogol a billentyű
- Weboldal: valódi gyártói kinézet. A 3D nézet a STEP-ből készült hálót (kb. 56 ezer háromszög, sima árnyalás, fekete házak, cián betétek) rajzolja saját, külső könyvtár nélküli WebGL renderelővel; telefonon és böngészőben is működik, hotspot módban is (nincs CDN)
- A háló gzip-elt fájl (`armold_mesh.bin.gz`, kb. 540 KB) az ESP LittleFS-én van (`/mesh.gz`), a weboldalról tölthető fel egyszer, firmware-frissítés után is megmarad. Nem része a firmware-nek és a repónak (gyártói geometria)
- Új végpontok: `GET /mesh` (gzip), `POST /mesh` (feltöltés; üres törzs = törlés). Hálóbetöltés közben ~1-2 s-ra lassabb a vezérlő HTTP szál; fizikai mozgás közben ne nyiss új lapot (a watchdog biztonságosan megállítja a kart)
- Háló nélkül, vagy ha nincs WebGL, a korábbi egyszerű rajz látszik
- A vászon az eszköz pixelsűrűségéhez igazodik (éles kép mobilon is)

## v0.6.2 (hardveren még nem tesztelt)
- Weboldal: tömör, árnyékolt 3D kar (festő-algoritmus, hengerek és dobozok a STEP-ből vett méretekkel, a kin üzenetből építve), TCP-pont és szerszámtengelyek (X piros, Y zöld, Z kék)
- Nézetváltó gombok (ISO, Elöl, Oldal, Felül), nagyítás (+/−, görgő), húzással forgatás
- A megjelenés stilizált: nem a gyártói alkatrészmodell

## v0.6.1 (hardveren még nem tesztelt)
- Kinematika a gyártói STEP-ből: J2/J3/J4 magasság 130/295/460, J5 eltolás 71,2, J6 magasság 605 mm. A J2-J4 távolság (330 mm) a valódi karon mérve igazolt; a Sweep Sync-ből illesztett modell 324 mm-t adott
- `KinProfile::CAD` (alap) és `KinProfile::SWEEP` (csak regressziós teszthez); TCP nullhelyzetben: X 0, Y 24,7, Z 605

## v0.6.0 (hardveren még nem tesztelt)
- Numerikus inverz kinematika (`kin::inverse`, csillapított legkisebb négyzetek, ízületi határokkal): közeli tippről 400/400 véletlen pózra < 0,02 mm / 0,02 fok
- Egyenes vonalú TCP-pálya (`LinearPath`, trapéz sebességprofil, helyzet lineáris, állás slerp)
- Új parancsok: `movel x y z rx ry rz [mm/s]` és `jogl x|y|z|rx|ry|rz <mm|fok> [mm/s]`
- A brain 40 Hz-en követi a pályát: tick-enként IK, ízületi sebességkorlát (a pályaidő lassul, a geometria nem), szingularitás-védelem
- Indulás előtt a teljes pálya végig van számolva: ha nem járható (hatótáv, határ, szingularitás), nem indul el
- Fizikai módban lineáris mozgáshoz mind a 6 ízület online és referenciázott kell
- `docs/roadmap.md`: mérföldkövek és állapotuk
- Weboldal: "Derékszögű mozgás" kártya (jog gombok 1/5/10/25 mm, Move to position), billentyűk: W/S Y, A/D X, E/Q Z, R/F forgatás Z körül

## v0.5.1 (hardveren még nem tesztelt)
- Referenciafelvétel (`ref`): referencia nélkül nincs fizikai mozgás; ha egy motor offline lesz, a referenciája elvész; `zero` is referenciázza az ízületet
- Weboldal: "Referencia felvétel" gomb, `Ref: n/n` jelzés, `docs/usage.md` (napi indítás)

## v0.5.0 (hardveren még nem tesztelt)
- Előre kinematika (`kinematics.*`), a Sweep Sync 15 mért pózán validálva (max 0,05 mm / 0,05 fok)
- Állapotüzenet `tcp` mezővel, `kin` modellüzenet; a weboldalon TCP kijelzés (X, Y, Z, RX, RY, RZ) és drótvázas 3D nézet

## v0.4.0 (hardveren még nem tesztelt)
- Virtual / Physical mód (indulás: Virtual), szinkronizált mozgás (`movej`, `home`, `sync`)
- Ízületi csúszkák, mentett pozíciók (mappákkal) és szekvenciák; a szekvenciát az ESP futtatja (LittleFS)
- A weboldal átalakítva, az üzembe helyezési kártyák lenyithatóak

## v0.3.0 (hardveren még nem tesztelt)
- `firmware/brain`: soros + WebSocket parancsnyelv, WiFi (STA, ha nincs: saját hotspot), weboldal, konfiguráció flash-ben, ARM és kapcsolat-figyelés, OTA
- `cmd_parser`, `json_out` (PC-n tesztelve), weboldal-teszt (jsdom), CI: brain fordítás + `.bin` artifact

## v0.2.2
- `axis_test`: `L` parancs, kézi határ-tanítás (javasolt `config.h` sort ad)

## v0.2.1 (hardveren még nem tesztelt)
- 6 tengely (Armold mechanika, 26:1 áttétel), indulási határok és sebességek a `config.h`-ban

## v0.2.0 (hardveren még nem tesztelt)
- `Axis` osztály: állapot, szög, enable, nullázás, mozgás szoftveres határokkal, leállítás
- `CanTransport` interfész + `TwaiBus` (ESP32), hamis motoros PC-s tesztek
- `axis_test` sketch (1-5 tengely, soros parancsok)

## v0.1.0 (hardveren még nem tesztelt)
- Repó-struktúra és dokumentáció
- `RobotCan` protokollkönyvtár (ellenőrzőösszeg, keretépítés, válaszértelmezés)
- `can_test`: 1 db SERVO42D lekérdezése, engedélyezés, vészleállítás
