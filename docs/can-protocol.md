# CAN protokoll

500 kbps, 11 bites (standard) keretek. Forrás: MKS SERVO42D/57D CAN User Manual V1.0.9
(github.com/makerbase-motor/MKS-SERVO42D-57D). A többbájtos értékek MSB elöl.

## ID-k
| ID | Eszköz |
|---|---|
| 0 | broadcast (nincs válasz) |
| 1-5 | SERVO42D tengelyek |
| 6 | fenntartva (6. tengely) |
| 10 | gripper (saját firmware) |

## Keret
`[kód] [adat...] [CRC]`, ahol `CRC = (ID + kód + adatok) & 0xFF`.
A motor ugyanazzal az ID-val válaszol.

| Kód | Funkció | Válasz adata |
|---|---|---|
| 0x31 | összegzett enkóder | int48, 16384 / motorfordulat |
| 0x3A | enable állapot | 0 / 1 |
| 0xF1 | futási állapot | 0 hiba, 1 áll, 2 gyorsul, 3 lassul, 4 teljes sebesség, 5 homing, 6 kalibráció |
| 0xF3 | enable (1) / disable (0) | 1 siker |
| 0xF7 | vészleállítás | 0 sikertelen |
| 0xF5 | abszolút mozgás (v0.2) | 0 hiba, 1 indul, 2 kész, 3 végállás |
