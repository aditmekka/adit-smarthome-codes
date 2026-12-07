# Arduino IDE sketches

One self-contained sketch per demo, for the Arduino IDE. Every library the
sketches need is in the `libraries/` folder; nothing is downloaded from
Library Manager.

## Setup

Windows: double-click `install_libraries.cmd`, or run it from a terminal.

```bat
install_libraries.cmd
```

macOS / Linux:

```sh
sh install_libraries.sh
```

The installer links each library from `libraries/` into the Arduino IDE
sketchbook's `libraries/` folder: a directory junction on Windows, a symlink
elsewhere. A library already installed at the same name and version is left
alone. Restart the Arduino IDE afterwards.

A plain-text walkthrough in English and Indonesian is in
[INSTALL-LIBRARIES.txt](INSTALL-LIBRARIES.txt).

If you would rather not run the installer, set the Arduino IDE's
**Sketchbook location** (File -> Preferences -> Sketchbook location) to this
folder. The IDE then uses `libraries/` directly. Restart the IDE.

## Sketches

| Sketch | Libraries |
| --- | --- |
| `dht/dht.ino` | LiquidCrystal_I2C, DHT sensor library, Adafruit Unified Sensor |
| `ldr/ldr.ino` | LiquidCrystal_I2C, Adafruit NeoPixel |
| `pn532/pn532.ino` | LiquidCrystal_I2C, Adafruit PN532, Adafruit BusIO, Adafruit NeoPixel, ESP32Servo |
| `pir/pir.ino` | LiquidCrystal_I2C, Adafruit NeoPixel |
| `rain/rain.ino` | LiquidCrystal_I2C, ESP32Servo |
| `smarthome/smarthome.ino` | all of the above |
| `smarthome_iot/smarthome_iot.ino` | all of the above (Wi-Fi and WebServer come with the ESP32 core) |

## Libraries

| Library | Version |
| --- | --- |
| LiquidCrystal_I2C | 1.1.4 |
| DHT sensor library | 1.4.7 |
| Adafruit Unified Sensor | 1.1.15 |
| Adafruit NeoPixel | 1.15.6 |
| Adafruit PN532 | 1.3.4 |
| Adafruit BusIO | 1.17.4 |
| ESP32Servo | 3.2.1 |

Adafruit Unified Sensor is used by the DHT library; Adafruit BusIO is used
by the PN532 library. Both are in `libraries/`.

LiquidCrystal_I2C declares `architectures=avr`. The Arduino IDE prints a
compatibility warning for the ESP32, but the library compiles and runs; it
only uses `Wire`.

## Opening a sketch

Open the `.ino` file in the Arduino IDE, pick `DOIT ESP32 DEVKIT V1` and the
port, then compile. Install the ESP32 board package first if the board does
not appear (Boards Manager: **esp32 by Espressif Systems**). The sketches are
tested with core 3.3.10.

`pins.h` is the wiring reference. Each sketch has its own copy.

## Installer options

The `.cmd` and `.sh` installers take the same flags:

```bat
install_libraries.cmd --dry-run
install_libraries.cmd --copy
install_libraries.cmd --remove
install_libraries.cmd --force
install_libraries.cmd --sketchbook "D:\Arduino"
```

```sh
sh install_libraries.sh --dry-run
sh install_libraries.sh --copy
sh install_libraries.sh --remove
sh install_libraries.sh --force
sh install_libraries.sh --sketchbook "$HOME/Arduino"
```

`--dry-run` shows the plan. `--copy` copies instead of linking. `--remove`
undoes the links. `--force` replaces an existing library folder with the
bundled version; it deletes the old folder, so use it only when you mean to
pin that library. `--sketchbook` overrides the auto-detected sketchbook.
