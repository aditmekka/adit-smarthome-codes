// flash.js - Web Serial + esptool-js. Writes one demo's firmware to an ESP32
// DevKit. The bootloader, partition table and boot_app0 are shared by every
// demo, so they live once in firmware/common/.

import { ESPLoader, Transport } from '../vendor/esptool-js/bundle.js';

// Matches the board in platformio.ini: esp32doit-devkit-v1 (dio, 40 MHz, 4 MB).
const FLASH_OPTIONS = {
  flashMode: 'dio',
  flashFreq: '40m',
  flashSize: '4MB',
};

const COMMON_IMAGES = [
  { url: 'firmware/common/bootloader.bin', address: 0x1000 },
  { url: 'firmware/common/partitions.bin', address: 0x8000 },
  { url: 'firmware/common/boot_app0.bin', address: 0xe000 },
];

const APP_ADDRESS = 0x10000;

const wait = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

// Starts the new firmware. esptool-js's own hard reset only releases RTS, so
// it does nothing when RTS is already released (the normal state after a
// connect) and the chip stays in the ROM loader. This pulses EN (RTS) with
// GPIO0 (DTR) released, which boots the application.
export async function resetBoard(transport, sleep = wait) {
  await transport.setDTR(false);
  await transport.setRTS(true);
  await sleep(100);
  await transport.setRTS(false);
  await sleep(100);
}

export function serialSupported() {
  return typeof navigator !== 'undefined' && 'serial' in navigator;
}

// Asks the user to pick the board's USB serial port. Needs a user click.
export function requestBoard() {
  return navigator.serial.requestPort();
}

async function fetchImage(url) {
  const response = await fetch(url, { cache: 'no-cache' });
  if (!response.ok) {
    const error = new Error(`${url} (${response.status})`);
    error.code = 'MISSING_FIRMWARE';
    throw error;
  }
  return new Uint8Array(await response.arrayBuffer());
}

// Flashes demoId to the board on `port`. onLog gets text lines, onProgress
// gets a 0..1 fraction across all the images.
export async function flashDemo(port, demoId, { onLog, onProgress }) {
  const log = (line) => onLog?.(line);

  const images = [
    ...COMMON_IMAGES,
    { url: `firmware/${demoId}.bin`, address: APP_ADDRESS },
  ];

  log('Downloading firmware…');
  const loaded = [];
  for (const image of images) {
    loaded.push({ data: await fetchImage(image.url), address: image.address });
  }
  const total = loaded.reduce((sum, image) => sum + image.data.length, 0);

  const transport = new Transport(port, false);
  const loader = new ESPLoader({
    transport,
    baudrate: 921600,
    terminal: {
      clean() {},
      writeLine(line) {
        log(line);
      },
      write(text) {
        log(text);
      },
    },
  });

  try {
    const chip = await loader.main();
    log(`Connected to ${chip}`);

    let done = 0;
    await loader.writeFlash({
      fileArray: loaded,
      ...FLASH_OPTIONS,
      eraseAll: false,
      compress: true,
      reportProgress: (fileIndex, written) => {
        const finished = loaded.slice(0, fileIndex).reduce((sum, image) => sum + image.data.length, 0);
        onProgress?.((finished + written) / total);
        done = finished + written;
      },
    });
    onProgress?.(1);
    log(`Wrote ${done} bytes`);

    log('Resetting the board to run the new demo…');
    await resetBoard(transport);
    log('Reset sent. The board should now be running the new demo.');
  } finally {
    try {
      await transport.disconnect();
    } catch (e) {
      // The port may already be closed after a failed write.
    }
  }
}
