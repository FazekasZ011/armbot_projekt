# 3D modell a weboldalon

A weboldal két módon rajzolja a kart:

1. **Valódi háló (ajánlott):** a gyártói STEP-ből készült, lebutított háló (kb. 56 ezer háromszög, sima árnyalás). A fájl neve `armold_mesh.bin.gz`, kb. 540 KB, az ESP flash-én (LittleFS, `/mesh.gz`) tárolódik. A böngésző induláskor letölti (`GET /mesh`), és WebGL-lel rajzolja; az ízületi szögekből az oldal számolja az egyes szegmensek helyzetét.
2. **Egyszerű rajz (tartalék):** ha nincs feltöltött háló vagy a böngésző nem tud WebGL-t, a korábbi hengerekből és dobozokból épített rajz látszik.

## Feltöltés
1. Nyisd meg a vezérlő oldalát, a "Kar és TCP" kártyán a **3D modell (STEP-ből)** részt.
2. Válaszd ki az `armold_mesh.bin.gz` fájlt, **Feltöltés**. Kb. néhány másodperc, utána az oldal azonnal átvált a valódi modellre.
3. A fájl a firmware-frissítés (OTA) után is megmarad. **Törlés** gombbal eltávolítható.

## Licenc és tárolás
A háló a gyártói geometriából származik, ezért **nem kerül a GitHub repóba és a firmware-be** (`.gitignore`: `*.gz`, `*.stp`, `*.stl`). A fájl csak a saját gépeden és az ESP-n van.

## Formátum (`ARM2`)
Tömörítés előtt: `"ARM2"`, `u16` kötegek száma; kötegenként: `u8 szegmens (0-9)`, `u8 szín (0 fekete ház, 1 cián, 2 szürke)`, `u16 csúcsok`, `u32 háromszögek`, `6 x f32` (min, méret), csúcsok `u16 x3` (a dobozban kvantálva), normálisok `i8 x3` (+1 bájt kitöltés, ha páratlan), indexek `u16 x3`. A koordináták a nullhelyzetű (minden szög 0) kar világkeretében vannak, ugyanabban a keretben mint a kinematika (`docs/kinematics.md`). A szegmens száma azt adja meg, hány ízülettel mozog együtt (0 = álló talp). A markoló: 6 = ház (J6-tal mozog), 7 és 8 = a két ujj (a nullhelyzeti keret X irányában, ±0–10 mm), 9 = fogaskerék (Y körül forog). A nyitást az oldal a markoló állapotából (0 % zárt … 100 % nyitott) számolja, az ujjak lökete `GRS` = 10 mm.

## Méret és erőforrás
- Flash: kb. 540 KB a LittleFS-ben (a partíció kb. 1,4 MB); a program mérete nem változik érdemben.
- ESP RAM és CPU: a kiszolgálás 2 KB-os darabokban, folyamatosan történik. A renderelés a böngészőben fut, az ESP-t nem terheli.
- A letöltés alatt (kb. 1-2 s) az ESP HTTP szála foglalt, ezért a vezérlés késhet; fizikai mozgás közben ne nyiss új lapot.

## Markoló (Micro Gripper MK II)
A háló a `Micro_Gripper_MK_II.step`-ből készül (a gyártói karmarkoló helyett): alap, ház, sínek, fogaskerék, két fogasléces csúszka és a hosszú ujjak (`Long Arm`; a `Short Arm` ugyanabban a helyzetben van, csak rövidebb, ezért kimarad). A modell nyitott állású (az ujjak között 20 mm), a zárás ujjanként 10 mm. A markoló a J6 peremén ül, a TCP (a nullhelyzeti `(0; 24,7; 605)`) az ujjak tapadófelületének közepén van, így a kinematika nem változott. A nyitás iránya nullhelyzetben a világ X tengelye. A modell a nullhelyzeti `GRS`, `GRR` és `GRC` konstansaival igazítható a `page.h`-ban. A szervókar állva marad (a belső áttétel nincs animálva).

Az ujjak és a fogaskerék a Virtuális módban és a valódi markoló állapotával is mozognak. Új hálót kell feltölteni az ESP-re (a régi háló működik tovább, csak a markoló nem látszik animáltan).
