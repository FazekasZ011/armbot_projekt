# Parancs- és eseményprotokoll

Ugyanaz a szöveges parancsnyelv megy a soros porton (115200) és a WebSocketen (`ws://<ip>/ws`).
Egy parancs egy sor. Az ízületek számozása 1-től. A kar csak `arm 1` után mozog.

## Parancsok
| Parancs | Jelentés |
|---|---|
| `mode virtual\|physical` | Virtual (alap, indításkor): a kar nem mozog, az ESP szimulálja az ízületeket. Physical: valódi mozgás ARM után |
| `ref` | referenciafelvétel: a jelenlegi állás lesz a 0° minden online ízületen (csak Physical, a kar ismert nullhelyzetben álljon). Referencia nélkül nincs fizikai mozgás |
| `sync` | virtuális szögek := fizikai szögek (csak a referenciázott, online ízületeken) |
| `home [fok/s]` | minden ízület a 0°-ra (szinkronizáltan) |
| `movej <a1>..<aN> [fok/s]` | minden ízület a megadott szögre, egyszerre érkeznek meg |
| `grip <0-100\|open\|close> [%/s] [mA]` | markoló mozgatása (0 zárt, 100 nyitott). Physical módban ARM kell. Zárás közben az áramkorláton (mA, alap 450) túl megállt = tárgy |
| `grip stop` / `grip release` | a markoló megáll és tart / elengedi a servót (ARM nélkül is) |
| `gripcfg <us nyitott> <us zárt>` | a markoló végállásai (µs, 500-2500), a csomóponton mentve; csak Physical módban |
| `movel <x> <y> <z> <rx> <ry> <rz> [mm/s]` | egyenes vonalú TCP-mozgás a megadott pózra (mm, fok; alap 50 mm/s). Az Euler-szögek R = Rz·Ry·Rx szerint. Indulás előtt a teljes pálya ellenőrzött |
| `jogl <x\|y\|z\|rx\|ry\|rz> <mm\|fok> [mm/s]` | a TCP relatív elmozdítása a talp (világ) tengelyei szerint; rx/ry/rz a talp tengelye körüli forgatás. Mozgás közben a végpontot tolja tovább |
| `seq run\|loop <név>` | mentett szekvencia futtatása (egyszer / ismétlődően) |
| `seq stop` | szekvencia leállítása |
| `ping` | élek-jelzés (a weboldal 200 ms-onként küldi) |
| `arm 0\|1` | mozgás engedélyezése / tiltása (tiltáskor lassú stop) |
| `estop` | broadcast vészstop, ARM ki |
| `stop <j\|all>` | lassú leállás |
| `en <j\|all> 0\|1` | enable / disable (disable: a kar leeshet!) |
| `zero <j>` | a jelenlegi helyzet legyen 0 fok |
| `move <j> <fok> [fok/s]` | abszolút mozgás az ízületen, alap: 20 fok/s |
| `jog <j> <fok> [fok/s]` | relatív mozgás a jelenlegi szögtől |
| `learn <j> 0\|1` | kézi határ-tanítás indítása / vége |
| `cfg?` | konfiguráció lekérése |
| `cfg <j> <áttétel> <inv 0\|1> <min> <max> <maxrpm> <acc>` | konfiguráció mentése (flash) |
| `wifi <ssid>\|<jelszó>` | WiFi mentése és újraindítás (WPA2: 8-63 karakter, vagy üres) |
| `wifi?` | hálózati adatok |
| `reboot`, `help` | |

## Események (JSON, WebSocket)
- `{"t":"st","mode":0|1,"armed":0|1,"cl":<kliensek>,"seq":{"i":<lépés>,"n":<lépésszám>},"learn":{...},"axes":[{"id","on","en","s","d","v"}]}`, 10 Hz.
  `mode` 1 = virtual, `on` online, `en` enable, `s` MKS futási állapot (1 = áll), `d` fizikai ízületi szög, `v` virtuális szög (fokban), `rf` 1 = referenciázott.
  `gr`: markoló `{on, p, t, ma, f}`: online, nyitás %, cél %, áram mA, flagek (1 mozog, 2 tárgy, 4 túláram, 8 elengedve, 16 nincs áramérzékelő). Virtual módban szimulált.
- Az állapotüzenet `tcp` mezője: `[x,y,z,rx,ry,rz]` mm és fok (az aktív mód szögeiből).
- `{"t":"kin","ax":[...],"r0":[..9..],"p0":[..],"draw":[{"p":[..],"k":..}]}`: kinematikai modell (a `cfg?` válasza része), lásd `docs/kinematics.md`.
- `{"t":"cfg","axes":[{"id","gear","inv","min","max","rpm","acc"}]}`
- `{"t":"log","m":"..."}`, `{"t":"learned","id","min","max"}`, `{"t":"net","mode","ip","ssid"}`

## Biztonság
- Indításkor ARM = ki. A WebSocketen ARM-olt mozgásnál 700 ms-nál tovább tartó ping-hiány lassú stopot és ARM-kikapcsolást okoz.
- A határokat és a sebességkorlátot a firmware kényszeríti, a weboldal nem.
- 3D modell: `GET /mesh` (gzip-elt háló, `Content-Encoding: gzip`), `POST /mesh` (gzip fájl feltöltése, max. 900 KB; üres törzs törli). Lásd `docs/3d-model.md`.
- Firmware-frissítés (`POST /update`) közben a motorok vészstopot kapnak.
- Fizikai vészleállító kötelező.

## Mentett pozíciók és szekvenciák
A böngésző a `GET/POST /data/positions` és `/data/sequences` végponton tölti le és menti (legfeljebb 8192 bájt fájlonként,
az ESP flashében, LittleFS). Az ESP a szekvenciát maga futtatja, ezért a futás nem függ a WiFi-kapcsolattól.
A nevekben nem lehet `| ; : ,` és sortörés (a felület kicseréli).

    positions:  nev|mappa|a1,a2,a3,a4,a5,a6          (soronként egy pozíció, fokban)
    sequences:  nev|pozicio:fok/s:szunet_ms;...        (soronként egy szekvencia, legfeljebb 16 lépés)

Szekvencia futás közben a lépések szinkronizáltan mozognak (minden ízület egyszerre ér célba). Physical módban ARM kell;
ARM kikapcsolásra, vészstopra, kapcsolatvesztésre vagy módváltásra a szekvencia leáll.
