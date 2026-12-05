// i18n.js - interface strings. English is the default; Indonesian (id) is the
// second language. The choice is remembered in localStorage. Product names and
// hardware terms stay in English in both tables. LCD text in the preview is
// firmware output and stays English too.

const STRINGS = {
  en: {
    appName: 'Demo flasher',
    subtitle: '{n} demos with firmware',
    connectBoard: 'Connect board',
    changeBoard: 'Change board',
    noPort: 'No port',
    portSelected: 'Board selected',
    demos: 'DEMOS',
    preview: 'PREVIEW',
    playAgain: 'Play again',
    play: 'Play',
    pause: 'Pause',
    speed: 'Speed',
    previewNote: 'The preview is a scripted simulation of the firmware, not live data.',
    connections: 'CONNECTIONS FOR THIS DEMO',
    flash: 'Flash to board',
    flashing: 'Flashing…',
    connectFirst: 'Connect the board first.',
    flashDone: 'Done. The board is restarting into the new demo.',
    flashFailed: 'Flash failed: {error}',
    unsupported: 'This browser cannot talk to boards. Use Chrome or Edge on a computer.',
    firmwareMissing: 'The firmware for this demo is not published yet.',
    selectedPort: 'Port selected. Click Flash to write the demo.',
    connectFailed: 'Could not open the port: {error}',
    log: 'Log',
    footer: 'Works in Chrome or Edge on desktop. Use a USB cable that carries data.',
    board: 'ESP32 DevKit',
    lang: 'EN',
    partCaption: {
      lcd: 'LCD 1602',
      dht: 'DHT11',
      light: 'LDR',
      leds: 'WS2812B',
      tag: 'NFC tag',
      door: 'Sliding door',
      clothes: 'Clothes servo',
      rain: 'Rain sensor',
      pir: 'SR602 PIR',
      buzzer: 'Buzzer',
    },
  },
  id: {
    // Product name, not translated.
    appName: 'Demo flasher',
    subtitle: '{n} demo dengan firmware',
    connectBoard: 'Hubungkan board',
    changeBoard: 'Ganti board',
    noPort: 'Belum ada port',
    portSelected: 'Board dipilih',
    demos: 'DEMO',
    preview: 'PRATINJAU',
    playAgain: 'Putar ulang',
    play: 'Putar',
    pause: 'Jeda',
    speed: 'Kecepatan',
    previewNote: 'Pratinjau adalah simulasi firmware, bukan data langsung dari board.',
    connections: 'SAMBUNGAN UNTUK DEMO INI',
    flash: 'Unggah ke board',
    flashing: 'Mengunggah…',
    connectFirst: 'Hubungkan board dulu.',
    flashDone: 'Selesai. Board sedang restart dengan demo baru.',
    flashFailed: 'Gagal mengunggah: {error}',
    unsupported: 'Browser ini tidak bisa berkomunikasi dengan board. Gunakan Chrome atau Edge di komputer.',
    firmwareMissing: 'Firmware untuk demo ini belum tersedia.',
    selectedPort: 'Port dipilih. Klik Unggah untuk menulis demo.',
    connectFailed: 'Tidak bisa membuka port: {error}',
    log: 'Log',
    footer: 'Berjalan di Chrome atau Edge di desktop. Gunakan kabel USB yang bisa mentransfer data.',
    board: 'ESP32 DevKit',
    lang: 'ID',
    partCaption: {
      lcd: 'LCD 1602',
      dht: 'DHT11',
      light: 'LDR',
      leds: 'WS2812B',
      tag: 'NFC tag',
      door: 'Pintu geser',
      clothes: 'Servo jemuran',
      rain: 'Sensor hujan',
      pir: 'SR602 PIR',
      buzzer: 'Buzzer',
    },
  },
};

const STORAGE_KEY = 'flasher-lang';
let lang = 'en';

try {
  const saved = globalThis.localStorage?.getItem(STORAGE_KEY);
  if (saved === 'en' || saved === 'id') {
    lang = saved;
  }
} catch (e) {
  // Storage can be blocked; English is fine.
}

export function getLang() {
  return lang;
}

export function setLang(next) {
  if (!STRINGS[next]) {
    return;
  }
  lang = next;
  try {
    globalThis.localStorage?.setItem(STORAGE_KEY, next);
  } catch (e) {
    // Not persisted; still applies for this page view.
  }
}

// t('flashFailed', { error }) -> "Flash failed: ..."; missing keys show the key.
export function t(key, vars = {}) {
  const table = STRINGS[lang];
  const value = key.split('.').reduce((node, part) => node?.[part], table);
  if (typeof value !== 'string') {
    return key;
  }
  return value.replace(/\{(\w+)\}/g, (_, name) => (vars[name] ?? `{${name}}`));
}

// Localised text from a { en, id } pair.
export function pick(pair) {
  return pair[lang] ?? pair.en;
}
