# Arduino IDE sketches

One self-contained sketch per demo in `src/demo`, for people using the Arduino
IDE. The PlatformIO build and the web flasher still use `src/`.

## Setup

The libraries the sketches need are bundled as git submodules under
`libraries/`:

```bash
git submodule update --init --recursive
```

Then run the installer for your platform. It needs no Python or other
runtime. On Windows you can double-click the `.cmd`; it pauses at the end so
you can read the result.

```bat
arduino-sketch\install_libraries.cmd
```

```sh
sh arduino-sketch/install_libraries.sh
```

The installer links each bundled library into the Arduino IDE sketchbook's
`libraries/` folder: a directory junction on Windows, a symlink elsewhere. A
library already installed at the same name and version is left alone. Restart
the Arduino IDE afterwards.

If you would rather not touch the sketchbook, point the IDE's **Sketchbook
location** (File → Preferences) at `arduino-sketch/` instead. The bundled
`libraries/` folder is then used directly, with no installer run.

## Sketches

| Sketch | Demo source | Bundled libraries |
| --- | --- | --- |
| `dht/dht.ino` | [demo_dht.cpp](../src/demo/demo_dht.cpp) | LiquidCrystal_I2C, DHT sensor library, Adafruit Unified Sensor |
| `ldr/ldr.ino` | [demo_ldr.cpp](../src/demo/demo_ldr.cpp) | LiquidCrystal_I2C, Adafruit NeoPixel |
| `pn532/pn532.ino` | [demo_pn532.cpp](../src/demo/demo_pn532.cpp) | LiquidCrystal_I2C, Adafruit PN532, Adafruit BusIO, Adafruit NeoPixel, ESP32Servo |
| `pir/pir.ino` | [demo_pir.cpp](../src/demo/demo_pir.cpp) | LiquidCrystal_I2C, Adafruit NeoPixel |
| `rain/rain.ino` | [demo_rain.cpp](../src/demo/demo_rain.cpp) | LiquidCrystal_I2C, ESP32Servo |
| `smarthome/smarthome.ino` | [demo_smarthome.cpp](../src/demo/demo_smarthome.cpp) | all of the above |
| `smarthome_iot/smarthome_iot.ino` | [demo_smarthome_iot.cpp](../src/demo/demo_smarthome_iot.cpp) | all of the above (Wi-Fi and WebServer come with the ESP32 core) |

## Bundled libraries

| Library | Version | Submodule | Upstream |
| --- | --- | --- | --- |
| LiquidCrystal_I2C | 1.1.4 | `libraries/LiquidCrystal_I2C` | [marcoschwartz/LiquidCrystal_I2C](https://github.com/marcoschwartz/LiquidCrystal_I2C) |
| DHT sensor library | 1.4.7 | `libraries/DHT_sensor_library` | [adafruit/DHT-sensor-library](https://github.com/adafruit/DHT-sensor-library) |
| Adafruit Unified Sensor | 1.1.15 | `libraries/Adafruit_Sensor` | [adafruit/Adafruit_Sensor](https://github.com/adafruit/Adafruit_Sensor) |
| Adafruit NeoPixel | 1.15.6 | `libraries/Adafruit_NeoPixel` | [adafruit/Adafruit_NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) |
| Adafruit PN532 | 1.3.4 | `libraries/Adafruit_PN532` | [adafruit/Adafruit-PN532](https://github.com/adafruit/Adafruit-PN532) |
| Adafruit BusIO | 1.17.4 | `libraries/Adafruit_BusIO` | [adafruit/Adafruit_BusIO](https://github.com/adafruit/Adafruit_BusIO) |
| ESP32Servo | 3.2.1 | `libraries/ESP32Servo` | [madhephaestus/ESP32Servo](https://github.com/madhephaestus/ESP32Servo) |

These are the versions PlatformIO resolves from `platformio.ini`.

LiquidCrystal_I2C declares `architectures=avr`. The Arduino IDE prints a
compatibility warning for the ESP32, but the library compiles and runs; it
only uses `Wire`.

## Opening a sketch

Open the `.ino` file in the Arduino IDE, pick `DOIT ESP32 DEVKIT V1` and the
port, then compile. Install the ESP32 board package first if the board does
not appear (Boards Manager: **esp32 by Espressif Systems**). The sketches are
tested with core 3.3.10.

`pins.h` is the wiring reference. Each sketch has its own copy; the sketches
do not read the PlatformIO `include/` folder.

## Installer options

The `.cmd` and `.sh` installers take the same flags:

```bat
arduino-sketch\install_libraries.cmd --dry-run
arduino-sketch\install_libraries.cmd --copy
arduino-sketch\install_libraries.cmd --remove
arduino-sketch\install_libraries.cmd --force
arduino-sketch\install_libraries.cmd --sketchbook "D:\Arduino"
```

```sh
sh arduino-sketch/install_libraries.sh --dry-run
sh arduino-sketch/install_libraries.sh --copy
sh arduino-sketch/install_libraries.sh --remove
sh arduino-sketch/install_libraries.sh --force
sh arduino-sketch/install_libraries.sh --sketchbook "$HOME/Arduino"
```

`--dry-run` shows the plan. `--copy` copies instead of linking. `--remove`
undoes the links. `--force` replaces an existing library folder with the
bundled version; it deletes the old folder, so use it only when you mean to
pin that library. `--sketchbook` overrides the auto-detected sketchbook.

## Generated files

The `.ino`, `main.h`, `pins.h` and `demo_*` files in each sketch folder are
generated from `src/demo`, `include/pins.h` and `sync.py`. Do not edit them
by hand. After changing a demo:

```bash
python arduino-sketch/sync.py
```

`python arduino-sketch/sync.py --check` reports drift without writing.
See [AGENTS.md](AGENTS.md) for the mapping and the exact transformation
rules.
