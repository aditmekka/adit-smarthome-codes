// demo_smarthome_iot.cpp - demo_smarthome plus a web server on the ESP32's own
// Wi-Fi access point. The server runs in the same loop as the house, so it
// reads and writes the same state without any locking.
#include "main.h"
#include <WiFi.h>
#include <WebServer.h>

// Change the network name and password here. The password needs 8+ characters.
static const char AP_SSID[] = "SMART-HOME";
static const char AP_PASSWORD[] = "smarthome";

static WebServer server(80);

static const char INDEX_HTML[] = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SMART HOME</title>
<style>
body{font-family:system-ui,sans-serif;margin:16px;background:#111;color:#eee}
h1{font-size:22px;margin:4px 0 12px}
h2{font-size:16px;color:#aaa;margin:18px 0 6px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px}
.card{background:#1d1d1d;border-radius:8px;padding:10px}
.k{color:#888;font-size:12px}
.v{font-size:20px;margin-top:4px}
.row{margin:8px 0}
button{margin:2px;padding:8px 12px;border:0;border-radius:6px;background:#2d6cdf;color:#fff;font-size:14px}
</style></head><body>
<h1>SMART HOME</h1>
<div class="grid" id="cards"></div>
<h2>Controls</h2>
<div class="row">Door:
 <button onclick="cmd('/api/door?mode=auto')">auto</button>
 <button onclick="cmd('/api/door?mode=open')">open</button>
 <button onclick="cmd('/api/door?mode=close')">close</button>
</div>
<div class="row">Clothes:
 <button onclick="cmd('/api/clothes?mode=auto')">auto</button>
 <button onclick="cmd('/api/clothes?mode=in')">in</button>
 <button onclick="cmd('/api/clothes?mode=out')">out</button>
</div>
<div class="row">LEDs:
 <button onclick="cmd('/api/leds?mode=auto')">auto</button>
 <button onclick="cmd('/api/leds?mode=off')">off</button>
</div>
<div class="row">Buzzer:
 <button onclick="cmd('/api/beep?ms=200')">beep</button>
</div>
<script>
function card(k, v) {
  return '<div class="card"><div class="k">' + k + '</div><div class="v">' + v + '</div></div>';
}
function render(s) {
  document.getElementById('cards').innerHTML =
    card('Temperature', s.temp === null ? '--' : s.temp + ' C') +
    card('Humidity', s.hum === null ? '--' : s.hum + ' %') +
    card('Light', s.light + ' %') +
    card('LEDs', s.leds + ' % (' + s.ledMode + ')') +
    card('Rain', s.wet + ' % wet') +
    card('Clothes', s.clothes + ' (' + s.clothesMode + ')') +
    card('Door', s.door + ' (' + s.doorMode + ')') +
    card('Motion', s.motion ? 'yes' : 'no') +
    card('Motion events', s.events) +
    card('Last tag', s.uid || '-') +
    card('Tag', s.denied ? 'INVALID' : 'ok') +
    card('Uptime', s.uptime + ' s');
}
async function refresh() {
  try {
    render(await (await fetch('/api/status')).json());
  } catch (e) {}
}
async function cmd(url) {
  try {
    await fetch(url, {method: 'POST'});
  } catch (e) {}
  refresh();
}
refresh();
setInterval(refresh, 1000);
</script>
</body></html>
)HTML";

static const char *door_mode_name(const doorMode_t mode) {
    switch (mode) {
    case DOOR_FORCE_OPEN:
        return "open";
    case DOOR_FORCE_CLOSED:
        return "close";
    default:
        return "auto";
    }
}

static const char *clothes_mode_name(const clothesMode_t mode) {
    switch (mode) {
    case CLOTHES_FORCE_IN:
        return "in";
    case CLOTHES_FORCE_OUT:
        return "out";
    default:
        return "auto";
    }
}

static const char *led_mode_name(const ledMode_t mode) {
    return (mode == LEDS_OFF) ? "off" : "auto";
}

// DHT11 reads whole numbers, so round. NaN becomes JSON null.
static void format_reading(char *out, const size_t size, const float value) {
    if (isnan(value)) {
        snprintf(out, size, "null");
    } else {
        snprintf(out, size, "%d", (int)(value + 0.5f));
    }
}

static void send_status(void) {
    const smarthomeState_t *s = demo_smarthome_state();
    char temp[8];
    char hum[8];
    char json[600];

    format_reading(temp, sizeof(temp), s->temperature_c);
    format_reading(hum, sizeof(hum), s->humidity_pct);

    snprintf(json, sizeof(json),
             "{\"temp\":%s,\"hum\":%s,\"light\":%u,\"leds\":%u,\"ledMode\":\"%s\","
             "\"wet\":%u,\"clothes\":\"%s\",\"clothesMode\":\"%s\","
             "\"door\":\"%s\",\"doorMode\":\"%s\","
             "\"motion\":%s,\"events\":%lu,\"denied\":%s,\"uid\":\"%s\","
             "\"uptime\":%lu,\"ip\":\"%s\"}",
             temp, hum, (unsigned)s->light_pct, (unsigned)s->led_pct,
             led_mode_name(s->led_mode),
             (unsigned)s->wetness_pct, s->clothes_inside ? "in" : "out",
             clothes_mode_name(s->clothes_mode),
             s->door_open ? "open" : "closed", door_mode_name(s->door_mode),
             s->motion ? "true" : "false", (unsigned long)s->motion_events,
             s->denied ? "true" : "false", s->last_uid,
             (unsigned long)s->uptime_s, s->ip);

    server.send(200, "application/json", json);
}

static void handle_index(void) {
    server.send(200, "text/html", INDEX_HTML);
}

static void handle_door(void) {
    const String mode = server.arg("mode");

    if (mode == "auto") {
        demo_smarthome_set_door_mode(DOOR_AUTO);
    } else if (mode == "open") {
        demo_smarthome_set_door_mode(DOOR_FORCE_OPEN);
    } else if (mode == "close") {
        demo_smarthome_set_door_mode(DOOR_FORCE_CLOSED);
    } else {
        server.send(400, "text/plain", "mode must be auto, open or close");
        return;
    }
    send_status();
}

static void handle_clothes(void) {
    const String mode = server.arg("mode");

    if (mode == "auto") {
        demo_smarthome_set_clothes_mode(CLOTHES_AUTO);
    } else if (mode == "in") {
        demo_smarthome_set_clothes_mode(CLOTHES_FORCE_IN);
    } else if (mode == "out") {
        demo_smarthome_set_clothes_mode(CLOTHES_FORCE_OUT);
    } else {
        server.send(400, "text/plain", "mode must be auto, in or out");
        return;
    }
    send_status();
}

static void handle_leds(void) {
    const String mode = server.arg("mode");

    if (mode == "auto") {
        demo_smarthome_set_led_mode(LEDS_AUTO);
    } else if (mode == "off") {
        demo_smarthome_set_led_mode(LEDS_OFF);
    } else {
        server.send(400, "text/plain", "mode must be auto or off");
        return;
    }
    send_status();
}

static void handle_beep(void) {
    long ms = server.arg("ms").toInt();

    if (ms <= 0) {
        ms = 200;
    } else if (ms > 2000) {
        ms = 2000;
    }
    demo_buzzer_beep((uint32_t)ms);
    send_status();
}

static void handle_not_found(void) {
    server.send(404, "text/plain", "not found");
}

void demo_smarthome_iot_setup(void) {
    demo_smarthome_setup();

    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(AP_SSID, AP_PASSWORD)) {
        Serial.println("SMART-HOME: access point failed to start");
    }

    const String ip = WiFi.softAPIP().toString();
    demo_smarthome_set_ip(ip.c_str());
    Serial.printf("SMART-HOME: join \"%s\", open http://%s\n", AP_SSID, ip.c_str());

    server.on("/", HTTP_GET, handle_index);
    server.on("/api/status", HTTP_GET, send_status);
    server.on("/api/door", HTTP_POST, handle_door);
    server.on("/api/clothes", HTTP_POST, handle_clothes);
    server.on("/api/leds", HTTP_POST, handle_leds);
    server.on("/api/beep", HTTP_POST, handle_beep);
    server.onNotFound(handle_not_found);
    server.begin();
}

void demo_smarthome_iot_loop(void) {
    demo_smarthome_loop();
    server.handleClient();
}
