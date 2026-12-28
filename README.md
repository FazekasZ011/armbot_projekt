# Robotkar (ESP32-C3 + MKS SERVO42D + CAN gripper)

## Mappák
| Mappa | Tartalom |
|---|---|
| `firmware/` | Feltölthető sketchek (egy mappa = egy program) |
| `libraries/RobotCan/` | Közös, hardverfüggetlen kód (ID-k, protokoll) |
| `tests/` | PC-n futó tesztek |
| `docs/` | Architektúra, **ütemterv (`roadmap.md`)**, protokoll, üzembe helyezés |

## Fejlesztőkörnyezet
- VS Code + "Arduino Community Edition" kiegészítő (`vscode-arduino.vscode-arduino-community`).
  A Microsoft eredeti Arduino kiegészítőjét már nem fejlesztik.
- `arduino-cli`, `esp32` boardcsomag **3.3.0**.
- Board: ESP32C3 Dev Module, **USB CDC On Boot: Enabled**.

## Fordítás és feltöltés (a repó gyökeréből)
    arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
    arduino-cli core install esp32:esp32@3.3.0 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
    arduino-cli compile --libraries libraries firmware/can_test
    arduino-cli upload -p COM5 firmware/can_test
    arduino-cli monitor -p COM5 -c baudrate=115200

A `COM5` helyére a saját portod kerül. Ha a kiegészítőből fordítasz, másold vagy linkeld a
`libraries/RobotCan` mappát a sketchbook `libraries` mappájába.

## Sketchek
| Sketch | Mire jó |
|---|---|
| `firmware/can_test` | 1 motor nyers lekérdezése |
| `firmware/axis_test` | 1-6 tengely: nullázás, mozgás határokkal, leállítás (soros) |
| `firmware/brain` | **A fő program:** WiFi + weboldal + soros konzol, konfiguráció flash-ben, OTA |
| `firmware/gripper` | Gripper csomópont (ESP32-C3, CAN ID 10): servo + áramfigyelés, lásd `docs/gripper.md` |

## PC-s teszt
    sh tests/run.sh

## Verziókezelés
- `main`: mindig fordul és hardveren kipróbált.
- Munka `feature/<téma>` ágon, utána merge a `main`-be.
- Commit: `feat:`, `fix:`, `docs:`, `test:`, `refactor:`.
- Verzió: `vMAJOR.MINOR.PATCH` tag + `CHANGELOG.md` bejegyzés.

## A fő program (brain) feltöltése
    arduino-cli compile --libraries libraries --upload -p COM5 firmware/brain
Utána: csatlakozz a **Armold-Robot** hotspotra (jelszó: `armold-robot`), böngészőben `http://192.168.4.1`.
Saját hálózat: a weboldal WiFi kártyáján add meg az SSID-t és a WPA2 jelszót, utána `http://armold.local`.
Firmware-frissítés később böngészőből: GitHub Actions -> a futás `brain-wroom32` artifactja (`brain.ino.bin`) -> weboldal "Firmware frissítés".
A parancsnyelv és az adatformátumok: `docs/ws-protocol.md`.
A firmware **Virtual módban** indul (a kar nem mozog). Mozgáshoz: PHYSICAL gomb, **Referencia felvétel** (a kar ismert nullhelyzetben álljon), majd ARM. Részletek: `docs/usage.md`.
