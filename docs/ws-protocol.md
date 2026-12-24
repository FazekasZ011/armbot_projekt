# Parancs- és eseményprotokoll

Ugyanaz a szöveges parancsnyelv megy a soros porton (115200) és a WebSocketen (`ws://<ip>/ws`).
Egy parancs egy sor. Az ízületek számozása 1-től. A kar csak `arm 1` után mozog.

## Parancsok
| Parancs | Jelentés |
|---|---|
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
- `{"t":"st","armed":0|1,"cl":<kliensek>,"learn":{"id":..,"min":..,"max":..},"axes":[{"id","on","en","s","d"}]}`, 10 Hz.
  `on` online, `en` enable, `s` MKS futási állapot (1 = áll), `d` ízületi szög fokban.
- `{"t":"cfg","axes":[{"id","gear","inv","min","max","rpm","acc"}]}`
- `{"t":"log","m":"..."}`, `{"t":"learned","id","min","max"}`, `{"t":"net","mode","ip","ssid"}`

## Biztonság
- Indításkor ARM = ki. A WebSocketen ARM-olt mozgásnál 700 ms-nál tovább tartó ping-hiány lassú stopot és ARM-kikapcsolást okoz.
- A határokat és a sebességkorlátot a firmware kényszeríti, a weboldal nem.
- Firmware-frissítés (`POST /update`) közben a motorok vészstopot kapnak.
- Fizikai vészleállító kötelező.
