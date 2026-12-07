# Demo flasher

A static page that flashes the ESP32 demos to a DevKit board from Chrome or
Edge, using the Web Serial API and [esptool-js](https://github.com/espressif/esptool-js).
It has no build step.

## Layout

| Path | What it is |
| --- | --- |
| `index.html`, `css/`, `js/` | The page. `js/demos.js` lists the demos and their preview scenarios. |
| `vendor/esptool-js/` | Pinned `esptool-js` 0.7.1 bundle and its Apache-2.0 licence. |
| `firmware/` | Built images, **not in git**. The Pages workflow writes them. |

The firmware folder holds `common/bootloader.bin`, `common/partitions.bin`,
`common/boot_app0.bin`, and one `<demo id>.bin` per demo.

## Publishing

`.github/workflows/pages.yml` runs on every push to `main`. It:

1. builds each demo in its own parallel job with `-DDEMO_ACTIVE=DEMO_<ID>`
   and uploads its images as an artifact,
2. assembles `site/` from this folder and the images,
3. deploys `site/` to GitHub Pages.

PlatformIO packages are cached per `platformio.ini`, and build objects are
cached per demo, so most runs only recompile what changed.

Enable it once in the repository settings: **Settings → Pages → Build and
deployment → Source: GitHub Actions**. The site is then at
`https://aditmekka.github.io/adit-smarthome-codes/`.

## Testing locally

Web Serial needs a secure context. `http://localhost` counts.

```bash
# 1. Build one demo and copy its images in (matching the CI layout)
PLATFORMIO_BUILD_FLAGS="-D DEMO_ACTIVE=DEMO_RAIN" pio run -e esp32doit-devkit-v1
mkdir -p web-flasher/firmware/common
cp .pio/build/esp32doit-devkit-v1/firmware.bin web-flasher/firmware/rain.bin
cp .pio/build/esp32doit-devkit-v1/bootloader.bin .pio/build/esp32doit-devkit-v1/partitions.bin web-flasher/firmware/common/
cp ~/.platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin web-flasher/firmware/common/

# 2. Serve the folder
cd web-flasher && python -m http.server 8000
```

Open `http://localhost:8000` in Chrome or Edge.

## Adding a demo

1. Add a `DEMO_<ID>` define and a branch in `include/main.h` and `src/main.cpp`.
2. Add the id to the `DEMOS` list in `.github/workflows/pages.yml`.
3. Add an entry to `js/demos.js` with its text (EN and ID), pins, connections
   and scenario. Keep the scenario in line with the firmware.
4. Add the demo to `arduino-sketch/sync.py` and run
   `python arduino-sketch/sync.py`, so the Arduino IDE mirror stays in step.

## Notes

- The LCD text in the preview is the firmware's English output in both languages.
- The preview is a scripted simulation of the firmware, not live data.
- Flashing uses the board's `dio` / 40 MHz / 4 MB settings, the same as `platformio.ini`.
