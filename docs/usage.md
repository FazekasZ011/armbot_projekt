# Napi használat

## Bekapcsolás utáni teendők (Physical mód)
A motorok nullpontja **kikapcsoláskor elvész**, és a kar hátrameghajtható, ezért bekapcsolás után a kar helyzete ismeretlen.
A firmware addig nem enged fizikai mozgást, amíg az ízület nincs **referenciázva**.

1. Kapcsold be a motortápot, a kar álljon az **ismert nullhelyzetben** (függőleges, minden ízület 0°).
   Ajánlott: a kart mindig ebben a helyzetben hagyd kikapcsolás előtt, vagy told kézzel vissza (az ízületek bekapcsolás előtt
   kézzel mozgathatók).
2. Nyisd meg az oldalt. Válaszd a **PHYSICAL** módot (megerősítés), és ellenőrizd, hogy a "Robot" jelzés mutatja az online ízületeket.
3. Nyomd meg a **Referencia felvétel** gombot, és erősítsd meg. A jelenlegi állás lesz a 0° mind a 6 ízületen.
   A "Ref: n/n" jelzés zöldre vált.
4. **ARM** be, majd mozgathatod a kart.

## Derékszögű mozgás (v0.6)
- A **Derékszögű mozgás** kártya a TCP-t mozgatja egyenes pályán. Előbb mindig **Virtual** módban próbáld ki.
- Jog: lépésköz (mm és fok) és sebesség (mm/s), gombok vagy billentyűk: W/S = Y+/−, A/D = X−/+, E/Q = Z+/−, R/F = forgatás Z körül.
  Az irányok a robot talpához (világ) kötöttek. Ha egy irány fordított, jelezd, a billentyűkiosztás egy sorban cserélhető.
- Move to position: az **Aktuális** gomb kitölti a mezőket, módosítsd, majd **Move to position**.
- Fizikai módban mind a 6 ízületnek online és referenciázottnak kell lennie, plusz ARM.
- Ha a pálya nem járható (hatótávon kívül, ízületi határon kívül, szingularitás), a napló megmondja, és a kar nem indul el.
- Az első fizikai próba: kis lépés (1 mm), alacsony sebesség (10 mm/s), kéz a vészstopon.

## Mikor vész el a referencia?
- Ha egy motor offline lesz (kikapcsolt tápja, kábel), a firmware automatikusan elveszi a referenciáját, és az újra online jövő
  ízületnél új referenciafelvétel kell. Ez azért van, mert a motor nullpontja a tápkimaradással elvész.
- Az offline ízületet a referenciafelvétel kihagyja; ha később online lesz, külön kell referenciázni.

## Biztonság
- Virtual módban nincs mozgás. Physical módban referencia **és** ARM kell.
- Fizikai vészleállító mindig legyen kéznél (a STOP gomb és az Esc is vészstopot küld, de a tápbontás a biztos).
- A kar letiltott (disable) vagy tápmentes ízületen leeshet: a mozgatás előtt és a letiltás előtt támaszd alá.

## Markoló
- A Markoló kártyán a csúszka 0 (zárt) és 100 (nyitott) között állít, elengedéskor indul a mozgás. Nyit/Zár gombok, Megáll (tart), Elenged (a servo nem tart).
- Zárás közben, ha az áram a korlát fölé megy és ott marad, a markoló megáll és tartja a tárgyat ("tárgy megfogva"). A korlát mA-ben állítható.
- Virtual módban a markoló szimulált. Physical módban a mozgás ARM-hoz kötött. Üzembe helyezés: `docs/gripper.md`.


## Kalibrációs varázsló (v0.11)
A "Kalibrációs varázsló" kártyát nyisd ki: végigvezet a fizikai módon, referencián, ARM-en, az irányok ellenőrzésén (hibás irány: "Fordított") és a határok tanításán. Vészleállító legyen kéznél.

## Pozíciók és szekvenciák rendezése
Pozíciók: Átnevez (a szekvenciákban is átíródik), ↑↓ sorrend a mappán belül, Mappa, Frissít. Szekvenciák: ↑↓, átnevezés a szerkesztőben, lépés ⧉ másolása.

## Sima mozgás (S-görbe, v0.12)
Az Ízületi szögek kártyán a "sima mozgás (S-görbe)" jelölőnégyzettel (vagy `smooth 1` paranccsal) a kar lágyabban indul és áll meg. Érvényes: Alaphelyzet, `movej`, mentett pozíciók, szekvencia, `movel`/`jogl`. Az egy ízületes csúszka és a `move`/`jog` nem érintett. Fizikai módban először Virtuálisban próbáld ki, majd kis sebességgel a karon. A gyorsulás és a jerk a `config.h`-ban állítható (`JOINT_ACC`, `JOINT_JERK`, `LIN_JERK`).

## Folyamatos jog és simítás (v0.13)
- **Jog:** koppintás a −/+ gombon vagy egy billentyűn = lépés a megadott méretben. 0,25 s-nál hosszabb nyomás = folyamatos mozgás, elengedésre lassan megáll. A "Mozgatás" kártyán a sebesség mezőkkel állítható. Ha a böngésző lapja háttérbe kerül vagy a kapcsolat megszakad, a kar megáll.
- **Simítás:** a szekvencia lépésénél a "° simítás" mező megadja, hány fokra a céltól induljon a következő lépés. 0 = pontos megállás. Csak a "sima mozgás (S-görbe)" bekapcsolásakor és 0 ms szünetnél hat; markolós lépésnél nem. Nagy simításnál a kar levágja a sarkot: a köztes pozíciót nem éri el pontosan.
