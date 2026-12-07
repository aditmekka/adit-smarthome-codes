# AGENTS.md - keeping arduino-sketch in sync

> Maintainer notes for the source repository. If you received this folder as
> a standalone package, read INSTALL-LIBRARIES.txt instead.

`arduino-sketch/` is a generated Arduino IDE mirror of `src/demo`.
`src/demo` and `include/pins.h` are the source of truth. Never fix a demo in
`arduino-sketch/`: change the project source, then regenerate.

The libraries the sketches need are git submodules under `libraries/`, pinned
to the versions PlatformIO resolves. Do not edit files inside a submodule.

## Checkout and install

```bash
git submodule update --init --recursive
```

Then run the native installer, which needs no Python:

```bat
arduino-sketch\install_libraries.cmd
```

```sh
sh arduino-sketch/install_libraries.sh
```

The installer links the bundled libraries into the Arduino IDE sketchbook's
`libraries/` folder (junction on Windows, symlink elsewhere). It matches
libraries by `library.properties` name and version, so an existing install at
the same version is left alone. `--copy` copies instead, `--remove` undoes
the links, `--force` replaces a same-name library, and `--dry-run` shows the
plan.

The alternative, with no installer run, is to set the IDE's Sketchbook
location to `arduino-sketch/`; its `libraries/` folder is then used directly.

## Sync

```bash
python arduino-sketch/sync.py
```

Verify without writing:

```bash
python arduino-sketch/sync.py --check
```

`--check` exits non-zero and lists missing, out-of-date and stale files.

Run the sync after any edit under `src/demo/`, after any edit to
`include/pins.h`, and after adding, removing or renaming a demo. The sync
does not touch the library submodules.

## What is generated

Each sketch folder `arduino-sketch/<id>/` contains `<id>.ino`, `main.h`,
`pins.h`, and the `demo_*` sources the sketch needs.

| id | Copied sources | `<DHT.h>` in `main.h` |
| --- | --- | --- |
| `dht` | `demo_lcd`, `demo_buzzer`, `demo_dht` | yes |
| `ldr` | `demo_lcd`, `demo_buzzer`, `demo_ldr` | no |
| `pn532` | `demo_lcd`, `demo_buzzer`, `demo_pn532` | no |
| `pir` | `demo_lcd`, `demo_buzzer`, `demo_pir` | no |
| `rain` | `demo_lcd`, `demo_buzzer`, `demo_rain` | no |
| `smarthome` | `demo_lcd`, `demo_buzzer`, `demo_smarthome` | yes |
| `smarthome_iot` | `demo_lcd`, `demo_buzzer`, `demo_smarthome`, `demo_smarthome_iot` | yes |

The rules behind the table:

- `<id>.ino` is generated from the template in `sync.py`. `setup()` and
  `loop()` mirror `src/main.cpp`: LCD setup and startup, buzzer setup, the
  1.5 s splash delay, then `demo_<id>_setup()`; loop runs
  `demo_buzzer_update()` then `demo_<id>_loop()`.
- `main.h` is generated as a local version of `include/main.h`, without the
  `demo/` path prefix and reduced to the copied sources. It always includes
  `<Arduino.h>`, `pins.h`, `<Wire.h>` and `<LiquidCrystal_I2C.h>`, and adds
  `<DHT.h>` only for the rows marked yes.
- `pins.h` is copied verbatim from `include/pins.h`.
- Each copied `demo_*.h` / `demo_*.cpp` is the `src/demo` file verbatim,
  except that `#include <main.h>` becomes `#include "main.h"` so the
  sketch-local header wins.

The script deletes stale `demo_*` files it no longer expects.

## Adding or removing a demo

1. Add the demo under `src/demo/` and wire it into `include/main.h` and
   `src/main.cpp` as usual.
2. Add or remove its entry in `DEMOS` in `arduino-sketch/sync.py`.
   `sources` lists the `demo_*` basenames the sketch needs, `dht` is true
   when a copied source uses the DHT type, and `libs` is the Library Manager
   list printed in the `.ino` header.
3. Run `python arduino-sketch/sync.py`.
4. If the demo uses a library that is not bundled yet, add a submodule under
   `arduino-sketch/libraries/` pinned to the version PlatformIO resolves, add
   it to the README table, and re-run the installer.
5. If the demo is also offered by the web flasher, update
   `web-flasher/js/demos.js` and the matrix in
   `.github/workflows/pages.yml`.

## Updating a bundled library

1. Change the pin in `platformio.ini`, then let PlatformIO resolve it
   (`pio pkg update` or the next build). Read the installed version from
   `.pio/libdeps/esp32doit-devkit-v1/<name>/library.properties`.
2. Check out the matching tag in the submodule:

   ```bash
   git -C arduino-sketch/libraries/<name> fetch --tags
   git -C arduino-sketch/libraries/<name> checkout <tag>
   git add arduino-sketch/libraries/<name>
   ```

   LiquidCrystal_I2C has no 1.1.4 tag; it is pinned to the commit that
   `library.properties` calls 1.1.4.
3. Update the version in the README table.
4. Re-run the installer (`.cmd` or `.sh`). If the sketchbook already has a
   different version, it reports a mismatch; use `--force` to replace it.

## Verify

- `python arduino-sketch/sync.py --check` passes.
- `git submodule status` shows every library checked out with no leading `-`
  or `+`.
- `arduino-sketch\install_libraries.cmd --dry-run` (Windows) or
  `sh arduino-sketch/install_libraries.sh --dry-run` reports no missing links
  (or explains which existing versions it is reusing).
- Every sketch still compiles with the Arduino IDE toolchain. With the
  bundled libraries in the sketchbook:

  ```bash
  arduino-cli compile --clean \
    --fqbn esp32:esp32:esp32doit-devkit-v1 arduino-sketch/<id>
  ```

  Arduino IDE 2.x ships `arduino-cli` at
  `resources/app/lib/backend/resources/arduino-cli.exe` (Windows) if it is
  not on `PATH`. Without installing the libraries, the same check works with
  `--libraries arduino-sketch/libraries`.
