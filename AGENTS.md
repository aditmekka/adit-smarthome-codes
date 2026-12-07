# AGENTS.md

ESP32 smart-home demos built with PlatformIO (`src/`, `include/`,
`platformio.ini`). The web flasher under `web-flasher/` publishes one image
per demo from `.github/workflows/pages.yml`.

## Arduino sketches

`arduino-sketch/` is a generated Arduino IDE mirror of `src/demo`, with the
libraries it needs as git submodules under `arduino-sketch/libraries/`. It is
not part of the PlatformIO build. After a fresh clone:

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

After changing `src/demo/` or `include/pins.h`, regenerate the sketches:

```bash
python arduino-sketch/sync.py
```

Do not hand-edit the generated sketches or the submodule contents. See
[arduino-sketch/AGENTS.md](arduino-sketch/AGENTS.md) for the mapping,
transformation rules and verification steps.
