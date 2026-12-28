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

## Mikor vész el a referencia?
- Ha egy motor offline lesz (kikapcsolt tápja, kábel), a firmware automatikusan elveszi a referenciáját, és az újra online jövő
  ízületnél új referenciafelvétel kell. Ez azért van, mert a motor nullpontja a tápkimaradással elvész.
- Az offline ízületet a referenciafelvétel kihagyja; ha később online lesz, külön kell referenciázni.

## Biztonság
- Virtual módban nincs mozgás. Physical módban referencia **és** ARM kell.
- Fizikai vészleállító mindig legyen kéznél (a STOP gomb és az Esc is vészstopot küld, de a tápbontás a biztos).
- A kar letiltott (disable) vagy tápmentes ízületen leeshet: a mozgatás előtt és a letiltás előtt támaszd alá.
