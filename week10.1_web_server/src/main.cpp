#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Wi-Fi Configuration
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// DHT22 Configuration
#define DHT_PIN 19
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);

// OLED Configuration
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Web Server
WebServer server(80);

// Sensor Variables
float temperature = 0;
float humidity = 0;
bool sensorOk = false;

// Timer
unsigned long previousMillis = 0;
const long interval = 2000;


// ---------------- Web Dashboard ----------------
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 Cosmic Station</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  html, body { height: 100%; overflow: hidden; background: #030014; }
  body { font-family: 'Segoe UI', system-ui, sans-serif; color: #eef2ff; }
  canvas { position: fixed; inset: 0; width: 100%; height: 100%; display: block; cursor: crosshair; }
  header { position: fixed; top: 18px; left: 0; right: 0; text-align: center; pointer-events: none; }
  h1 { font-size: clamp(18px, 4vw, 30px); letter-spacing: .35em; text-transform: uppercase;
       background: linear-gradient(90deg, #22d3ee, #a78bfa, #f472b6, #22d3ee);
       background-size: 300% 100%; -webkit-background-clip: text; background-clip: text;
       color: transparent; animation: flow 6s linear infinite; }
  @keyframes flow { to { background-position: 300% 0; } }
  #status { margin-top: 8px; font-size: 12px; letter-spacing: .25em; color: #94a3b8; }
  .panels { position: fixed; left: 0; right: 0; bottom: 18px; display: flex;
            justify-content: center; gap: 14px; padding: 0 16px; pointer-events: none; }
  .panel { flex: 1; max-width: 240px; text-align: center; padding: 12px; border-radius: 18px;
           background: rgba(15,10,45,.55); border: 1px solid rgba(167,139,250,.35);
           backdrop-filter: blur(8px); box-shadow: 0 0 28px rgba(124,58,237,.25); }
  .label { font-size: 11px; letter-spacing: .25em; color: #a5b4fc; text-transform: uppercase; }
  .value { font-size: clamp(26px, 7vw, 40px); font-weight: 700; margin: 4px 0;
           text-shadow: 0 0 18px currentColor; }
  #t { color: #fdba74; }
  #h { color: #67e8f9; }
  .note { font-size: 12px; color: #cbd5e1; }
</style>
</head>
<body>
<canvas id="space"></canvas>
<header><h1>Cosmic Station</h1><div id="status">SEARCHING FOR SIGNAL</div></header>
<div class="panels">
  <div class="panel"><div class="label">Core heat</div><div class="value" id="t">--</div><div class="note" id="tn">&nbsp;</div></div>
  <div class="panel"><div class="label">Atmosphere</div><div class="value" id="h">--</div><div class="note" id="hn">&nbsp;</div></div>
</div>

<script>
const cv = document.getElementById('space'), c = cv.getContext('2d');
const el = id => document.getElementById(id);
const TAU = Math.PI * 2, rnd = (a, b) => a + Math.random() * (b - a);
let W, H, cx, cy, R;
let temp = 24, hum = 40, tShow = 24, hShow = 40;
let warp = 0, time = 0, last = 0, mx = 0, my = 0;
const waves = [], comets = [];

const stars = Array.from({length: 260}, () => ({x: rnd(-1, 1), y: rnd(-1, 1), z: rnd(.05, 1)}));
const orbit = Array.from({length: 320}, () => ({a: rnd(0, TAU), r: rnd(1.45, 2.25), s: rnd(.6, 1.4), size: rnd(.6, 2.4)}));

function resize() {
  const d = Math.min(window.devicePixelRatio || 1, 2);
  W = innerWidth; H = innerHeight;
  cv.width = W * d; cv.height = H * d;
  c.setTransform(d, 0, 0, d, 0, 0);
  cx = W / 2; cy = H * .46;
  R = Math.min(W * .2, H * .17);
}
addEventListener('resize', resize);
resize();

addEventListener('pointermove', e => { mx = e.clientX / W - .5; my = e.clientY / H - .5; });
addEventListener('pointerdown', () => { warp = 1; waves.push({r: R, a: 1}); });

// 5 C and below = blue, 45 C and above = red
function hue() {
  const k = Math.min(Math.max((tShow - 5) / 40, 0), 1);
  return 220 - 210 * k;
}

function drawStars(dt) {
  const speed = .03 + warp * 1.1;
  for (const s of stars) {
    const old = s.z;
    s.z -= speed * dt;
    if (s.z <= .05) { s.x = rnd(-1, 1); s.y = rnd(-1, 1); s.z = 1; continue; }
    const x = cx + s.x / s.z * W * .35, y = cy + s.y / s.z * H * .35;
    const px = cx + s.x / old * W * .35, py = cy + s.y / old * H * .35;
    c.strokeStyle = 'rgba(200,215,255,' + (1.1 - s.z) + ')';
    c.lineWidth = (1 - s.z) * 2.2 + .3;
    c.beginPath(); c.moveTo(px, py); c.lineTo(x + .6, y); c.stroke();
  }
}

function drawOrbit(front, x, y, h, dt) {
  const spin = .12 + Math.max(tShow, 0) / 90;
  for (const p of orbit) {
    if (!front) p.a = (p.a + dt * spin * p.s / p.r) % TAU;
    if ((Math.sin(p.a) > 0) !== front) continue;
    const ex = Math.cos(p.a) * p.r * R, ey = Math.sin(p.a) * p.r * R * .28;
    const tilt = -.32;
    c.fillStyle = 'hsla(' + (h + p.r * 60) + ',95%,72%,' + (front ? .95 : .4) + ')';
    c.beginPath();
    c.arc(x + ex * Math.cos(tilt) - ey * Math.sin(tilt),
          y + ex * Math.sin(tilt) + ey * Math.cos(tilt), p.size, 0, TAU);
    c.fill();
  }
}

// Wobbling plasma outline
function blob(x, y, radius, amp, phase) {
  c.beginPath();
  for (let i = 0; i <= 120; i++) {
    const a = i / 120 * TAU;
    const r = radius + amp * (Math.sin(a * 5 + time * 2 + phase) + Math.sin(a * 8 - time * 3 + phase)) / 2;
    const px = x + Math.cos(a) * r, py = y + Math.sin(a) * r;
    i ? c.lineTo(px, py) : c.moveTo(px, py);
  }
  c.closePath();
}

function drawPlanet(x, y, h) {
  const glow = c.createRadialGradient(x, y, R * .5, x, y, R * 2.4);
  glow.addColorStop(0, 'hsla(' + h + ',100%,60%,.5)');
  glow.addColorStop(1, 'hsla(' + h + ',100%,50%,0)');
  c.fillStyle = glow;
  c.fillRect(x - R * 2.4, y - R * 2.4, R * 4.8, R * 4.8);

  c.lineWidth = 1.5;
  for (let i = 0; i < 3; i++) {
    c.strokeStyle = 'hsla(' + (h + i * 45) + ',100%,70%,' + (.7 - i * .18) + ')';
    blob(x, y, R * (1.08 + i * .09), R * (.035 + Math.max(tShow, 0) / 900), i * 2);
    c.stroke();
  }

  const body = c.createRadialGradient(x - R * .35, y - R * .4, R * .05, x, y, R);
  body.addColorStop(0, 'hsl(' + (h + 35) + ',100%,85%)');
  body.addColorStop(.4, 'hsl(' + h + ',90%,55%)');
  body.addColorStop(1, 'hsl(' + (h - 40) + ',80%,12%)');
  c.fillStyle = body;
  c.beginPath(); c.arc(x, y, R, 0, TAU); c.fill();

  // Water level inside the planet = humidity
  c.save();
  c.beginPath(); c.arc(x, y, R, 0, TAU); c.clip();
  const level = y + R - 2 * R * Math.min(Math.max(hShow / 100, 0), 1);
  for (let k = 0; k < 2; k++) {
    c.fillStyle = k ? 'rgba(103,232,249,.38)' : 'rgba(56,189,248,.3)';
    c.beginPath(); c.moveTo(x - R, y + R);
    for (let i = -R; i <= R + 4; i += 4)
      c.lineTo(x + i, level + Math.sin(i / R * 5 + time * (2 + k) + k * 2) * R * .06);
    c.lineTo(x + R, y + R); c.closePath(); c.fill();
  }
  c.restore();
}

function drawEffects(x, y, h, dt) {
  for (let i = waves.length - 1; i >= 0; i--) {
    const w = waves[i];
    w.r += dt * R * 3.5; w.a -= dt * .7;
    if (w.a <= 0) { waves.splice(i, 1); continue; }
    c.strokeStyle = 'hsla(' + h + ',100%,75%,' + w.a + ')';
    c.lineWidth = 3;
    c.beginPath(); c.arc(x, y, w.r, 0, TAU); c.stroke();
  }
  if (Math.random() < dt * .6) comets.push({x: rnd(0, W), y: -20, vx: rnd(-320, -140), vy: rnd(180, 340), a: 1});
  for (let i = comets.length - 1; i >= 0; i--) {
    const m = comets[i];
    m.x += m.vx * dt; m.y += m.vy * dt; m.a -= dt * .5;
    if (m.a <= 0) { comets.splice(i, 1); continue; }
    const g = c.createLinearGradient(m.x, m.y, m.x - m.vx * .25, m.y - m.vy * .25);
    g.addColorStop(0, 'rgba(255,255,255,' + m.a + ')');
    g.addColorStop(1, 'rgba(167,139,250,0)');
    c.strokeStyle = g; c.lineWidth = 2;
    c.beginPath(); c.moveTo(m.x, m.y); c.lineTo(m.x - m.vx * .25, m.y - m.vy * .25); c.stroke();
  }
}

function frame(ms) {
  const dt = Math.min((ms - last) / 1000 || 0, .05);
  last = ms; time += dt;
  tShow += (temp - tShow) * dt * 3;
  hShow += (hum - hShow) * dt * 3;
  warp = Math.max(warp - dt * .7, 0);

  c.globalCompositeOperation = 'source-over';
  c.fillStyle = 'rgba(3,0,20,' + (.5 - warp * .3) + ')';
  c.fillRect(0, 0, W, H);
  c.globalCompositeOperation = 'lighter';

  const h = hue(), x = cx + mx * 28, y = cy + my * 28 + Math.sin(time) * 6;
  drawStars(dt);
  drawOrbit(false, x, y, h, dt);
  c.globalCompositeOperation = 'source-over';
  drawPlanet(x, y, h);
  c.globalCompositeOperation = 'lighter';
  drawOrbit(true, x, y, h, dt);
  drawEffects(x, y, h, dt);
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);

let first = true;
async function update() {
  try {
    const d = await (await fetch('/data', {cache: 'no-store'})).json();
    if (!d.ok) {
      el('status').textContent = 'SENSOR ERROR';
    } else {
      // A changed reading triggers a hyperspace jump and shockwave
      if (first || Math.abs(d.temperature - temp) > .4 || Math.abs(d.humidity - hum) > .9) {
        warp = 1; waves.push({r: R, a: 1});
        first = false;
      }
      temp = d.temperature; hum = d.humidity;
      el('t').textContent = temp.toFixed(1) + '°C';
      el('h').textContent = hum.toFixed(1) + '%';
      el('tn').textContent = temp < 18 ? 'Frozen orbit' : temp <= 30 ? 'Stable core' : 'Solar flare';
      el('hn').textContent = hum < 30 ? 'Desert winds' : hum <= 60 ? 'Breathable' : 'Ocean world';
      el('status').textContent = 'SIGNAL LOCKED • UPTIME ' + d.uptime + 's';
    }
  } catch (e) {
    el('status').textContent = 'SIGNAL LOST';
  }
  setTimeout(update, 2000);
}
update();
</script>
</body>
</html>
)rawliteral";


// Read Sensor
void readSensor() {
    float t = dht.readTemperature();
    float h = dht.readHumidity();

    sensorOk = !isnan(t) && !isnan(h);

    if (sensorOk) {
        temperature = t;
        humidity = h;
        Serial.printf("Temperature: %.1f C  Humidity: %.1f %%\n", temperature, humidity);
    } else {
        Serial.println("DHT22 Sensor Reading Failed!");
    }
}


// Display Values on OLED
void displayOLED() {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("ESP32 IoT Monitor");
    display.println("----------------");

    display.setCursor(0, 25);
    display.print("Temperature: ");
    display.print(temperature, 1);
    display.println(" C");
    display.println();
    display.print("Humidity: ");
    display.print(humidity, 1);
    display.println(" %");

    display.display();
}


// Webpage Handler
void handleRoot() {
    server.send_P(200, "text/html", INDEX_HTML);
}


// Live Data Handler (JSON)
void handleData() {
    char json[128];
    snprintf(json, sizeof(json),
             "{\"ok\":%s,\"temperature\":%.1f,\"humidity\":%.1f,\"uptime\":%lu}",
             sensorOk ? "true" : "false",
             temperature, humidity, millis() / 1000);
    server.send(200, "application/json", json);
}


// Setup
void setup() {
    Serial.begin(115200);
    dht.begin();
    Wire.begin(21, 22);

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println("OLED initialization failed!");
        while (true) {
            delay(1000);
        }
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("ESP32 IoT Monitor");
    display.println("Initializing...");
    display.display();

    // Connect Wi-Fi
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password, 6);
    Serial.print("Connecting to WiFi");

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("WiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    // Start Web Server
    server.on("/", handleRoot);
    server.on("/data", handleData);
    server.begin();
    Serial.println("Web Server Started!");

    readSensor();
    displayOLED();
    previousMillis = millis();
}


// Main Loop
void loop() {
    server.handleClient();

    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= interval) {
        previousMillis = currentMillis;
        readSensor();
        displayOLED();
    }

    delay(2);
}