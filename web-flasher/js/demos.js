// demos.js - the demos the flasher offers, with their preview scenarios.
//
// Each id matches a firmware image published as firmware/<id>.bin, built by
// the Pages workflow with -DDEMO_ACTIVE=DEMO_<ID> (see .github/workflows/pages.yml).
//
// Scenarios are hand-written from the firmware logic. Each step sets the parts
// it changes; the others keep their last value. LCD text is what the firmware
// prints, so it stays in English in both languages. `beep` is a buzzer on-time
// in ms. Keep these in step with the demo sources when the firmware changes.

export const DEMOS = [
  {
    id: 'dht',
    title: { en: 'Temperature and humidity', id: 'Suhu dan kelembapan' },
    desc: {
      en: 'Shows the room temperature and humidity from the DHT11 on the LCD, refreshed every two seconds.',
      id: 'Menampilkan suhu dan kelembapan ruangan dari DHT11 di LCD, diperbarui setiap dua detik.',
    },
    pins: ['GPIO4'],
    parts: ['lcd', 'dht'],
    leds: 0,
    connections: [
      { name: { en: 'DHT11', id: 'DHT11' }, pins: 'GPIO4' },
      { name: { en: 'LCD 1602 (I2C)', id: 'LCD 1602 (I2C)' }, pins: 'GPIO21, GPIO22' },
    ],
    scenario: {
      duration: 8000,
      steps: [
        { at: 0, lcd: ['TEMP --C', 'HUM --%'], dht: { t: null, h: null } },
        { at: 2000, lcd: ['TEMP 24C', 'HUM 55%'], dht: { t: 24, h: 55 } },
        { at: 4000, lcd: ['TEMP 25C', 'HUM 54%'], dht: { t: 25, h: 54 } },
        { at: 6000, lcd: ['TEMP 25C', 'HUM 53%'], dht: { t: 25, h: 53 } },
      ],
    },
  },
  {
    id: 'ldr',
    title: { en: 'Light-controlled LEDs', id: 'LED dikontrol cahaya' },
    desc: {
      en: 'The LDR reads the light level, shows it on the LCD, and fades the WS2812B LEDs in as the room gets darker.',
      id: 'LDR membaca tingkat cahaya, menampilkannya di LCD, dan menyalakan LED WS2812B bertahap saat ruangan makin gelap.',
    },
    pins: ['GPIO34', 'GPIO13'],
    parts: ['lcd', 'light', 'leds'],
    leds: 4,
    connections: [
      { name: { en: 'LDR', id: 'LDR' }, pins: 'GPIO34' },
      { name: { en: 'WS2812B matrix (2x2, 4 LEDs)', id: 'Matriks WS2812B (2x2, 4 LED)' }, pins: 'GPIO13' },
      { name: { en: 'LCD 1602 (I2C)', id: 'LCD 1602 (I2C)' }, pins: 'GPIO21, GPIO22' },
    ],
    scenario: {
      duration: 9000,
      steps: [
        { at: 0, lcd: ['LIGHT 80%', 'LEDS   0%'], light: 80, leds: { color: '#ffb45a', level: 0 } },
        { at: 3000, lcd: ['LIGHT 35%', 'LEDS  12%'], light: 35, leds: { level: 0.13 } },
        { at: 6000, lcd: ['LIGHT 10%', 'LEDS  25%'], light: 10, leds: { level: 0.26 } },
      ],
    },
  },
  {
    id: 'pn532',
    title: { en: 'NFC door lock', id: 'Kunci pintu NFC' },
    desc: {
      en: 'An allowed NFC tag opens the door servo for three seconds and turns the LEDs green. Unknown tags flash red and beep.',
      id: 'Tag NFC yang diizinkan membuka servo pintu selama tiga detik dan membuat LED hijau. Tag tak dikenal berkedip merah dan berbunyi.',
    },
    pins: ['GPIO21', 'GPIO22', 'GPIO15', 'GPIO13', 'GPIO27'],
    parts: ['lcd', 'tag', 'door', 'leds', 'buzzer'],
    leds: 4,
    connections: [
      { name: { en: 'PN532 NFC (I2C)', id: 'NFC PN532 (I2C)' }, pins: 'GPIO21, GPIO22' },
      { name: { en: 'Door servo', id: 'Servo pintu' }, pins: 'GPIO15' },
      { name: { en: 'WS2812B matrix (2x2, 4 LEDs)', id: 'Matriks WS2812B (2x2, 4 LED)' }, pins: 'GPIO13' },
      { name: { en: 'Buzzer (active low)', id: 'Buzzer (aktif rendah)' }, pins: 'GPIO27' },
      { name: { en: 'LCD 1602 (I2C)', id: 'LCD 1602 (I2C)' }, pins: 'GPIO21, GPIO22' },
    ],
    scenario: {
      duration: 9000,
      steps: [
        { at: 0, lcd: ['DOOR CLOSED', 'TAP A TAG'], door: { angle: 95, label: 'CLOSED' }, leds: { color: '#ffffff', level: 0.31 }, tag: { uid: null, status: null } },
        { at: 1500, lcd: ['DOOR OPEN', '79151CE6'], tag: { uid: '79151CE6', status: 'ok' }, door: { angle: 170, label: 'OPEN' }, leds: { color: '#00ff00', level: 0.31 }, beep: 100 },
        { at: 4500, lcd: ['DOOR CLOSED', '79151CE6'], tag: { uid: '79151CE6', status: null }, door: { angle: 95, label: 'CLOSED' }, leds: { color: '#ffffff', level: 0.31 } },
        { at: 6000, lcd: ['INVALID TAG', 'AB12CD34'], tag: { uid: 'AB12CD34', status: 'deny' }, leds: { color: '#ff0000', level: 0.31 }, beep: 400 },
        { at: 7500, lcd: ['DOOR CLOSED', 'AB12CD34'], tag: { uid: 'AB12CD34', status: null }, leds: { color: '#ffffff', level: 0.31 } },
      ],
    },
  },
  {
    id: 'pir',
    title: { en: 'Motion sensor', id: 'Sensor gerak' },
    desc: {
      en: 'The SR602 counts motion events on the LCD, lights the LED strip while it sees movement, and beeps on each event.',
      id: 'Sensor gerak SR602 menghitung kejadian di LCD, menyalakan strip LED saat ada gerakan, dan berbunyi pada setiap kejadian.',
    },
    pins: ['GPIO14', 'GPIO13', 'GPIO27'],
    parts: ['lcd', 'pir', 'leds', 'buzzer'],
    leds: 4,
    connections: [
      { name: { en: 'SR602 PIR', id: 'SR602 PIR' }, pins: 'GPIO14' },
      { name: { en: 'WS2812B matrix (2x2, 4 LEDs)', id: 'Matriks WS2812B (2x2, 4 LED)' }, pins: 'GPIO13' },
      { name: { en: 'Buzzer (active low)', id: 'Buzzer (aktif rendah)' }, pins: 'GPIO27' },
      { name: { en: 'LCD 1602 (I2C)', id: 'LCD 1602 (I2C)' }, pins: 'GPIO21, GPIO22' },
    ],
    scenario: {
      duration: 7000,
      steps: [
        { at: 0, lcd: ['PIR CLEAR', 'EVENTS 0'], pir: false, events: 0, leds: { color: '#ffffff', level: 0 } },
        { at: 1500, lcd: ['PIR MOTION', 'EVENTS 1'], pir: true, events: 1, leds: { level: 0.31 }, beep: 40 },
        { at: 3500, lcd: ['PIR CLEAR', 'EVENTS 1'], pir: false, leds: { level: 0 } },
        { at: 4500, lcd: ['PIR MOTION', 'EVENTS 2'], pir: true, events: 2, leds: { level: 0.31 }, beep: 40 },
        { at: 6000, lcd: ['PIR CLEAR', 'EVENTS 2'], pir: false, leds: { level: 0 } },
      ],
    },
  },
  {
    id: 'rain',
    title: { en: 'Rain-activated clothes line', id: 'Jemuran otomatis hujan' },
    desc: {
      en: 'The rain sensor shows wetness on the LCD and moves the clothes servo: wet pulls the clothes in, dry puts them out.',
      id: 'Sensor hujan menampilkan tingkat basah di LCD dan menggerakkan servo jemuran: saat basah jemuran ditarik masuk, saat kering dikeluarkan.',
    },
    pins: ['GPIO35', 'GPIO2'],
    parts: ['lcd', 'rain', 'clothes', 'buzzer'],
    leds: 0,
    connections: [
      { name: { en: 'Rain sensor', id: 'Sensor hujan' }, pins: 'GPIO35' },
      { name: { en: 'Clothes servo', id: 'Servo jemuran' }, pins: 'GPIO2' },
      { name: { en: 'Buzzer (active low)', id: 'Buzzer (aktif rendah)' }, pins: 'GPIO27' },
      { name: { en: 'LCD 1602 (I2C)', id: 'LCD 1602 (I2C)' }, pins: 'GPIO21, GPIO22' },
    ],
    scenario: {
      duration: 9000,
      steps: [
        { at: 0, lcd: ['RAIN DRY 10%', 'CLOTHES OUT'], wet: 10, clothes: { angle: 82, label: 'OUT' } },
        { at: 2000, lcd: ['RAIN DAMP 35%', 'CLOTHES OUT'], wet: 35 },
        { at: 4000, lcd: ['RAIN WET 70%', 'CLOTHES IN'], wet: 70, clothes: { angle: 5, label: 'IN' }, beep: 200 },
        { at: 7000, lcd: ['RAIN DRY 15%', 'CLOTHES OUT'], wet: 15, clothes: { angle: 82, label: 'OUT' } },
      ],
    },
  },
  {
    id: 'smarthome',
    title: { en: 'Smart home', id: 'Rumah pintar' },
    desc: {
      en: 'All sensors and actuators together on one board, with the LCD paging through the readings.',
      id: 'Semua sensor dan aktuator bersama dalam satu board, dengan LCD yang bergantian menampilkan pembacaan.',
    },
    pins: ['GPIO4', 'GPIO34', 'GPIO35', 'GPIO15', 'GPIO2', 'GPIO13', 'GPIO14', 'GPIO27', 'GPIO21', 'GPIO22'],
    parts: ['lcd', 'dht', 'light', 'leds', 'tag', 'door', 'rain', 'clothes', 'pir', 'buzzer'],
    leds: 4,
    connections: [
      { name: { en: 'DHT11', id: 'DHT11' }, pins: 'GPIO4' },
      { name: { en: 'LDR', id: 'LDR' }, pins: 'GPIO34' },
      { name: { en: 'Rain sensor', id: 'Sensor hujan' }, pins: 'GPIO35' },
      { name: { en: 'Door servo', id: 'Servo pintu' }, pins: 'GPIO15' },
      { name: { en: 'Clothes servo', id: 'Servo jemuran' }, pins: 'GPIO2' },
      { name: { en: 'WS2812B matrix (2x2, 4 LEDs)', id: 'Matriks WS2812B (2x2, 4 LED)' }, pins: 'GPIO13' },
      { name: { en: 'SR602 PIR', id: 'SR602 PIR' }, pins: 'GPIO14' },
      { name: { en: 'Buzzer (active low)', id: 'Buzzer (aktif rendah)' }, pins: 'GPIO27' },
      { name: { en: 'NFC PN532 + LCD (I2C)', id: 'NFC PN532 + LCD (I2C)' }, pins: 'GPIO21, GPIO22' },
    ],
    scenario: {
      duration: 15000,
      steps: [
        {
          at: 0, lcd: ['TEMP 24C', 'HUM 55%'], dht: { t: 24, h: 55 }, light: 60,
          leds: { color: '#ffffff', level: 0 }, door: { angle: 95, label: 'CLOSED' },
          clothes: { angle: 82, label: 'OUT' }, pir: false, events: 0, wet: 10,
          tag: { uid: null, status: null },
        },
        { at: 3000, lcd: ['LIGHT 60%', 'LEDS   0%'], light: 60 },
        { at: 6000, lcd: ['RAIN WET 70%', 'CLOTHES IN'], wet: 70, clothes: { angle: 5, label: 'IN' }, beep: 200 },
        {
          at: 9000, lcd: ['DOOR OPEN', '79151CE6'], tag: { uid: '79151CE6', status: 'ok' },
          door: { angle: 170, label: 'OPEN' }, leds: { color: '#00ff00', level: 0.31 }, beep: 100,
        },
        {
          at: 12000, lcd: ['PIR MOTION', 'EVENTS 1'], pir: true, events: 1,
          door: { angle: 95, label: 'CLOSED' }, tag: { status: null },
          leds: { color: '#ffffff', level: 0.16 },
        },
        { at: 13500, lcd: ['PIR CLEAR', 'EVENTS 1'], pir: false, leds: { level: 0 } },
      ],
    },
  },
  {
    id: 'smarthome_iot',
    title: { en: 'Smart home with web control', id: 'Rumah pintar dengan kontrol web' },
    desc: {
      en: 'The whole house plus a web page on the board\'s Wi-Fi access point, for live readings and manual control.',
      id: 'Seluruh rumah ditambah halaman web di access point Wi-Fi board, untuk pembacaan langsung dan kontrol manual.',
    },
    pins: ['GPIO4', 'GPIO34', 'GPIO35', 'GPIO15', 'GPIO2', 'GPIO13', 'GPIO14', 'GPIO27', 'GPIO21', 'GPIO22'],
    parts: ['lcd', 'dht', 'light', 'leds', 'tag', 'door', 'rain', 'clothes', 'pir', 'buzzer'],
    leds: 4,
    connections: [
      { name: { en: 'DHT11', id: 'DHT11' }, pins: 'GPIO4' },
      { name: { en: 'LDR', id: 'LDR' }, pins: 'GPIO34' },
      { name: { en: 'Rain sensor', id: 'Sensor hujan' }, pins: 'GPIO35' },
      { name: { en: 'Door servo', id: 'Servo pintu' }, pins: 'GPIO15' },
      { name: { en: 'Clothes servo', id: 'Servo jemuran' }, pins: 'GPIO2' },
      { name: { en: 'WS2812B matrix (2x2, 4 LEDs)', id: 'Matriks WS2812B (2x2, 4 LED)' }, pins: 'GPIO13' },
      { name: { en: 'SR602 PIR', id: 'SR602 PIR' }, pins: 'GPIO14' },
      { name: { en: 'Buzzer (active low)', id: 'Buzzer (aktif rendah)' }, pins: 'GPIO27' },
      { name: { en: 'NFC PN532 + LCD (I2C)', id: 'NFC PN532 + LCD (I2C)' }, pins: 'GPIO21, GPIO22' },
      { name: { en: 'Wi-Fi access point', id: 'Access point Wi-Fi' }, pins: 'SMART-HOME, 192.168.4.1' },
    ],
    scenario: {
      duration: 18000,
      steps: [
        {
          at: 0, lcd: ['TEMP 24C', 'HUM 55%'], dht: { t: 24, h: 55 }, light: 60,
          leds: { color: '#ffffff', level: 0 }, door: { angle: 95, label: 'CLOSED' },
          clothes: { angle: 82, label: 'OUT' }, pir: false, events: 0, wet: 10,
          tag: { uid: null, status: null }, ip: '192.168.4.1',
        },
        { at: 3000, lcd: ['LIGHT 60%', 'LEDS   0%'], light: 60 },
        { at: 6000, lcd: ['RAIN WET 70%', 'CLOTHES IN'], wet: 70, clothes: { angle: 5, label: 'IN' }, beep: 200 },
        {
          at: 9000, lcd: ['DOOR OPEN', '79151CE6'], tag: { uid: '79151CE6', status: 'ok' },
          door: { angle: 170, label: 'OPEN' }, leds: { color: '#00ff00', level: 0.31 }, beep: 100,
        },
        {
          at: 12000, lcd: ['PIR MOTION', 'EVENTS 1'], pir: true, events: 1,
          door: { angle: 95, label: 'CLOSED' }, tag: { status: null },
          leds: { color: '#ffffff', level: 0.16 },
        },
        { at: 13500, lcd: ['PIR CLEAR', 'EVENTS 1'], pir: false, leds: { level: 0 } },
        { at: 15000, lcd: ['NET', '192.168.4.1'] },
      ],
    },
  },
];
