#include <HTTPClient.h>
#include <WebServer.h>
#include <WiFi.h>

// ─── WiFi & Server
// ────────────────────────────────────────────────────────────
const char *ssid = "SMART FARMING";
const char *password = "B3NGK3L1T";
const char *flaskServerURL = "http://192.168.88.240:5000/api/sensor-data";

// ─── Pins
// ─────────────────────────────────────────────────────────────────────
#define PIN_TRIG 5
#define PIN_ECHO 18
#define PIN_WATER_ANALOG 35
#define PIN_SOIL_ANALOG 34

// ─── Sensor Constants
// ─────────────────────────────────────────────────────────
const int batasAmanCM = 20;   // tank considered "full" at this distance (cm)
const int TANK_MAX_CM = 60;   // tank considered "empty" at this distance (cm)
const int SOIL_KERING = 3500; // ADC raw value when soil is dry
const int SOIL_BASAH = 1500;  // ADC raw value when soil is wet

// ─── Moving Average: Soil (5 samples) ────────────────────────────────────────
#define SOIL_AVG 5
int soilBuf[SOIL_AVG] = {2500, 2500, 2500, 2500, 2500};
int soilBufIdx = 0;

// ─── Global Sensor Values (shared between loop & web handler)
// ─────────────────
float jarakAirCM = 60.0f; // default = TANK_MAX → water_level = 0% (aman, tidak
                          // salah baca 100%)
int waterLevelRaw = 0;
int pctAirGlobal = 0; // water_level %  — SATU variabel untuk semua output
int tanahPersen = 50;
int rawTanahGlobal = 2500; // stored from moving average — avoids double-read

// ─── Sensor Validity Flags ───────────────────────────────────────────────────
// Deteksi apakah sensor benar-benar terpasang atau hanya di udara/terputus
bool soilSensorValid    = false; // true jika ADC soil dalam range wajar (100–3950)
bool waterAnalogValid   = false; // true jika ADC water > 50

// ─── Timers
// ───────────────────────────────────────────────────────────────────
unsigned long lastSensorRead = 0;
unsigned long lastSerial = 0;
unsigned long lastKirimFlask = 0;

WebServer server(80);

// ─────────────────────────────────────────────────────────────────────────────
//  HTML PAGE  (served at "/")
// ─────────────────────────────────────────────────────────────────────────────
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1.0,maximum-scale=1.0,user-scalable=no">
<title>Smart Agriculture</title>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link href="https://fonts.googleapis.com/css2?family=Outfit:wght@300;400;600;800&family=Space+Mono:wght@400;700&display=swap" rel="stylesheet">
<style>
*,*::before,*::after{box-sizing:border-box;margin:0;padding:0}

:root{
  --bg: #090a0f;
  --surface: rgba(20, 22, 31, 0.65);
  --surface2: rgba(30, 34, 46, 0.8);
  --border: rgba(255, 255, 255, 0.08);
  --border-glow: rgba(255, 255, 255, 0.15);
  
  --sage: #00f0ff;
  --sky: #0088ff;
  --amber: #ffaa00;
  --red: #ff3366;
  --cream: #ffffff;
  --muted: #8b9bb4;
}

html,body{
  font-family:'Outfit',sans-serif;
  background:var(--bg);
  color:var(--cream);
  min-height:100vh;
  min-height:100dvh;
  overflow-x:hidden;
  -webkit-font-smoothing:antialiased;
}

/* ─── Insane Background Animation ─────────── */
.bg-wrap{
  position:fixed;inset:0;
  pointer-events:none;overflow:hidden;z-index:0;
  background: radial-gradient(circle at 50% 0%, #111424, #090a0f 70%);
}
.grid-bg {
  position: absolute; inset: -100%;
  background-image: 
    linear-gradient(rgba(255,255,255,0.03) 1px, transparent 1px),
    linear-gradient(90deg, rgba(255,255,255,0.03) 1px, transparent 1px);
  background-size: 50px 50px;
  transform: perspective(500px) rotateX(60deg) translateY(-100px) translateZ(-200px);
  animation: gridMove 15s linear infinite;
}
@keyframes gridMove {
  0% { transform: perspective(500px) rotateX(60deg) translateY(0) translateZ(-200px); }
  100% { transform: perspective(500px) rotateX(60deg) translateY(50px) translateZ(-200px); }
}
.orb {
  position: absolute; border-radius: 50%; filter: blur(80px); opacity: 0.5;
  mix-blend-mode: screen;
}
.orb-1 {
  width: 400px; height: 400px; background: #00f0ff; top: -100px; left: -100px;
  animation: orbDrift 20s ease-in-out infinite alternate;
}
.orb-2 {
  width: 300px; height: 300px; background: #0088ff; bottom: -50px; right: -50px;
  animation: orbDrift 25s ease-in-out infinite alternate-reverse;
}
@keyframes orbDrift{
  0%{transform:translate(0,0) scale(1);}
  100%{transform:translate(100px,100px) scale(1.2);}
}

/* Particles */
.particles { position: absolute; inset: 0; }
.particle {
  position: absolute; width: 3px; height: 3px; background: #fff; border-radius: 50%;
  box-shadow: 0 0 10px #fff, 0 0 20px #00f0ff;
  animation: floatUp linear infinite;
  opacity: 0;
}
@keyframes floatUp {
  0% { transform: translateY(100vh) scale(0); opacity: 0; }
  50% { opacity: 1; scale: 1; }
  100% { transform: translateY(-10vh) scale(0); opacity: 0; }
}

/* ─── Wrapper ────────────────────── */
.wrap{
  position:relative;z-index:10;
  max-width:520px;margin:0 auto;
  padding:0 16px 104px;
  perspective: 1000px;
}

/* ─── Header ─────────────────────── */
.header{padding:28px 0 20px; animation: slideDown 0.8s cubic-bezier(0.16, 1, 0.3, 1) forwards;}
@keyframes slideDown {
  from { transform: translateY(-30px); opacity: 0; }
  to { transform: translateY(0); opacity: 1; }
}
.header-row{
  display:flex;align-items:center;
  justify-content:space-between;
  margin-bottom:12px;
}
.logo{display:flex;align-items:center;gap:16px;}
.logo-icon{
  width:50px;height:50px;
  background: rgba(255,255,255,0.05);
  border:1px solid rgba(255,255,255,0.1);
  border-radius:16px;
  display:flex;align-items:center;justify-content:center;
  font-size:24px;
  box-shadow: 0 0 20px rgba(0, 240, 255, 0.2), inset 0 0 10px rgba(255,255,255,0.05);
  animation: pulseIcon 2s infinite alternate;
}
@keyframes pulseIcon {
  to { box-shadow: 0 0 30px rgba(0, 240, 255, 0.5), inset 0 0 15px rgba(255,255,255,0.1); transform: scale(1.05); }
}
.logo-text h1{
  font-size:22px;font-weight:800;
  color:var(--cream);letter-spacing:1px;line-height:1.2;
  text-shadow: 0 0 10px rgba(255,255,255,0.3);
}
.logo-text p{
  font-size:10px;color:var(--muted);
  letter-spacing:0.02em;
  background: linear-gradient(90deg, #00f0ff, #0088ff);
  -webkit-background-clip: text;
  -webkit-text-fill-color: transparent;
  font-weight: 800;
}
.live-badge{
  display:flex;align-items:center;gap:8px;
  padding:6px 14px;
  background:rgba(0, 240, 255, 0.1);
  border:1px solid rgba(0, 240, 255, 0.2);
  border-radius:100px;
  font-size:11px;font-weight:800;color:#00f0ff;
  letter-spacing:1px; text-transform:uppercase;
}
.live-dot{
  width:8px;height:8px;background:#00f0ff;
  border-radius:50%; box-shadow: 0 0 8px #00f0ff;
  animation:livePulse 1.5s ease-in-out infinite;
}
@keyframes livePulse{
  0%,100%{opacity:1;transform:scale(1); box-shadow: 0 0 12px #00f0ff;}
  50%{opacity:0.4;transform:scale(0.8); box-shadow: 0 0 2px #00f0ff;}
}

/* ─── Glassmorphism Cards ────────── */
.card {
  background: var(--surface);
  backdrop-filter: blur(20px);
  -webkit-backdrop-filter: blur(20px);
  border: 1px solid var(--border);
  border-radius: 24px;
  margin-bottom: 16px;
  overflow: hidden;
  position: relative;
  opacity: 0;
  transform: translateY(30px) translateZ(-50px) rotateX(10deg);
  animation: revealCard 0.8s cubic-bezier(0.16, 1, 0.3, 1) forwards;
  transition: all 0.4s cubic-bezier(0.16, 1, 0.3, 1);
  box-shadow: 0 20px 40px rgba(0,0,0,0.4), inset 0 1px 0 rgba(255,255,255,0.1);
}
@keyframes revealCard { to { opacity: 1; transform: translateY(0) translateZ(0) rotateX(0); } }
.card:hover {
  transform: translateY(-5px) scale(1.02);
  border-color: var(--border-glow);
  box-shadow: 0 30px 60px rgba(0, 240, 255, 0.1), inset 0 1px 0 rgba(255,255,255,0.2);
}
.card-body{padding:24px;}

/* ─── Liquid Circle Gauges ───────── */
.ring-layout{
  display:grid; grid-template-columns:auto 1fr; gap:24px; align-items:center;
}
.liquid-wrap {
  width: 110px; height: 110px;
  border-radius: 50%;
  position: relative;
  background: rgba(0,0,0,0.5);
  border: 2px solid rgba(255,255,255,0.1);
  box-shadow: 0 0 20px rgba(0,0,0,0.5), inset 0 0 20px rgba(0,0,0,0.8);
  overflow: hidden;
  display: flex; align-items: center; justify-content: center;
}
.liquid-wrap::after {
  content: ''; position: absolute; inset: 0;
  border-radius: 50%;
  box-shadow: inset 0 0 15px rgba(255,255,255,0.2);
  z-index: 10; pointer-events:none;
}
.wave {
  position: absolute; top: 100%; left: -50%;
  width: 200%; height: 200%;
  background: rgba(0, 240, 255, 0.8);
  border-radius: 40%;
  animation: spinWave 6s linear infinite;
  transition: top 1s cubic-bezier(0.16, 1, 0.3, 1), background 0.5s;
  z-index: 1;
}
.wave::before {
  content: ''; position: absolute; top: 0; left: 0; width: 100%; height: 100%;
  background: rgba(0, 136, 255, 0.5);
  border-radius: 45%;
  animation: spinWave 8s linear infinite reverse;
}
@keyframes spinWave { 100% { transform: rotate(360deg); } }

.liquid-center {
  position: relative; z-index: 20;
  text-align: center;
  text-shadow: 0 2px 5px rgba(0,0,0,0.8);
}
.ring-value{
  font-family:'Space Mono',monospace;
  font-size:32px;font-weight:700;line-height:1;
  color:#fff; letter-spacing: -1px;
}
.ring-unit{font-size:12px;color:rgba(255,255,255,0.8);margin-top:2px; font-weight:700;}
.liquid-wrap-sm { width: 85px; height: 85px; }
.liquid-wrap-sm .ring-value { font-size: 24px; }

/* ─── Typography & Elements ──────── */
.section-label{
  font-size:11px;font-weight:800;color:var(--sage);
  text-transform:uppercase;letter-spacing:2px;
  margin:24px 0 12px 4px;
  display: flex; align-items: center; gap: 8px;
}
.section-label::before {
  content: ''; width: 12px; height: 2px; background: var(--sage); border-radius: 2px;
  box-shadow: 0 0 8px var(--sage);
}

.card-info h3{
  font-size:18px;font-weight:800;color:var(--cream);
  margin-bottom:4px; letter-spacing:0.5px;
}
.card-info p{font-size:12px;color:var(--muted);margin-bottom:16px;}

.badge{
  display:inline-flex;align-items:center;
  padding:6px 14px;border-radius:8px;
  font-size:11px;font-weight:800;
  text-transform:uppercase;letter-spacing:1px;
  margin-bottom:14px;
  transition: all 0.3s cubic-bezier(0.16, 1, 0.3, 1);
  box-shadow: 0 4px 10px rgba(0,0,0,0.2);
}
.badge-ok{background:rgba(0, 240, 255, 0.15);color:#00f0ff;border:1px solid rgba(0, 240, 255, 0.3);}
.badge-warn{background:rgba(255, 170, 0, 0.15);color:var(--amber);border:1px solid rgba(255, 170, 0, 0.3);}
.badge-err{background:rgba(255, 51, 102, 0.15);color:var(--red);border:1px solid rgba(255, 51, 102, 0.3);}

.meta{
  display:flex;align-items:center;justify-content:space-between;
  padding-top:14px;border-top:1px solid rgba(255,255,255,0.06);
}
.meta-label{font-size:11px;color:var(--muted); font-weight:600;}
.meta-chip{
  font-family:'Space Mono',monospace;font-size:12px; font-weight:700;
  color:var(--cream);
  background:rgba(255,255,255,0.08);
  padding:4px 12px;border-radius:6px;
  box-shadow: inset 0 1px 0 rgba(255,255,255,0.1);
}

/* ─── Quick Stats ────────────────── */
.qs-bar{
  display:grid;grid-template-columns:repeat(3,1fr);gap:12px;
  margin-bottom:10px;
}
.qs-item{
  background:var(--surface);
  backdrop-filter: blur(10px);
  border:1px solid var(--border);
  border-radius:18px;
  padding:16px 10px;text-align:center;
  opacity:0;transform:translateY(20px) scale(0.95);
  animation:revealUp 0.6s cubic-bezier(0.16, 1, 0.3, 1) forwards;
  transition: transform 0.3s, background 0.3s;
}
.qs-item:hover { transform: translateY(-5px) scale(1); background: rgba(255,255,255,0.05); }
.qs-val{
  font-family:'Space Mono',monospace;
  font-size:22px;font-weight:700;
  color:var(--sage);
  text-shadow: 0 0 15px rgba(0, 240, 255, 0.4);
}
.qs-label{
  font-size:10px;color:var(--muted);
  text-transform:uppercase;letter-spacing:1px; font-weight:800;
  margin-top:6px;
}

@keyframes revealUp{ to{opacity:1;transform:translateY(0) scale(1);} }

/* ─── Two Col Grid ───────────────── */
.col-2{display:grid;grid-template-columns:1fr 1fr;gap:16px;}
.col-2 .card{margin-bottom:0;}
.col-2 .ring-layout{ grid-template-columns:1fr; gap:16px; justify-items:center; }
.col-2 .card-info{text-align:center; width:100%;}

/* ─── Value Pop Animation ────────── */
@keyframes dataPop{
  0%{transform:scale(1);}
  40%{transform:scale(1.15) translateY(-2px); color:#fff; text-shadow:0 0 20px #00f0ff;}
  100%{transform:scale(1);}
}
.pop{animation:dataPop 0.4s cubic-bezier(0.16, 1, 0.3, 1);}
</style>
</head>
<body>

<!-- Insane Background -->
<div class="bg-wrap">
  <div class="grid-bg"></div>
  <div class="orb orb-1"></div>
  <div class="orb orb-2"></div>
  <div class="particles" id="particles"></div>
</div>

<div class="wrap">

  <!-- Header -->
  <header class="header">
    <div class="header-row">
      <div class="logo">
        <div class="logo-icon">🌱</div>
        <div class="logo-text">
          <h1>Smart Agriculture</h1>
          <p>Ahmad Fauzan &bull; Reva Astrianthy &bull; Muhammad Fadel</p>
        </div>
      </div>
      <div class="live-badge">
        <div class="live-dot"></div>
        Live
      </div>
    </div>
  </header>

  <!-- Quick Stats -->
  <div class="qs-bar">
    <div class="qs-item" style="animation-delay:0.1s">
      <div class="qs-val" id="qsSoil">--%</div>
      <div class="qs-label">Tanah</div>
    </div>
    <div class="qs-item" style="animation-delay:0.2s">
      <div class="qs-val" id="qsTank">--%</div>
      <div class="qs-label">Tangki</div>
    </div>
    <div class="qs-item" style="animation-delay:0.3s">
      <div class="qs-val" id="qsRemba">---</div>
      <div class="qs-label">Remba</div>
    </div>
  </div>

  <!-- Soil Card -->
  <p class="section-label">Kelembaban Tanah</p>

  <div class="card" style="animation-delay:0.2s">
    <div class="card-body">
      <div class="ring-layout">
        
        <div class="liquid-wrap">
          <div class="wave" id="soilWave" style="top:100%"></div>
          <div class="liquid-center">
            <div class="ring-value" id="soilVal">--</div>
            <div class="ring-unit">%</div>
          </div>
        </div>

        <div class="card-info">
          <h3>Soil Moisture</h3>
          <p>Sensor Kapasitif Real-time</p>
          <span class="badge badge-ok" id="soilBadge">Memuat…</span>
          <div class="meta">
            <span class="meta-label">ADC Raw</span>
            <span class="meta-chip" id="soilRaw">----</span>
          </div>
        </div>
      </div>
    </div>
  </div>

  <!-- Water Level -->
  <p class="section-label">Level Air</p>

  <div class="col-2">
    <div class="card" style="animation-delay:0.3s">
      <div class="card-body">
        <div class="ring-layout">
          
          <div class="liquid-wrap liquid-wrap-sm">
            <div class="wave" id="tankWave" style="top:100%"></div>
            <div class="liquid-center">
              <div class="ring-value" id="tankPct">--</div>
              <div class="ring-unit">%</div>
            </div>
          </div>

          <div class="card-info">
            <h3>Tangki</h3>
            <span class="badge badge-ok" id="tankBadge" style="margin-top:6px">Memuat…</span>
            <div class="meta" style="margin-top:6px">
              <span class="meta-label">Jarak</span>
              <span class="meta-chip" id="tankDist">-- cm</span>
            </div>
          </div>
        </div>
      </div>
    </div>

    <div class="card" style="animation-delay:0.4s">
      <div class="card-body">
        <div class="ring-layout">
          
          <div class="liquid-wrap liquid-wrap-sm">
            <div class="wave" id="rembaWave" style="top:100%"></div>
            <div class="liquid-center">
              <div class="ring-value" id="rembaVal">--</div>
              <div class="ring-unit">ADC</div>
            </div>
          </div>

          <div class="card-info">
            <h3>Remba</h3>
            <span class="badge badge-ok" id="rembaBadge" style="margin-top:6px">Memuat…</span>
            <div class="meta" style="margin-top:6px">
              <span class="meta-label">Status</span>
              <span class="meta-chip" id="rembaStatus">--</span>
            </div>
          </div>
        </div>
      </div>
    </div>
  </div>

</div>

<script>
(function(){
  var INTERVAL = 300; // Super fast polling
  var prev = { soil:0, tank:0, remba:0 };

  // Generate particles
  var pContainer = document.getElementById('particles');
  for(let i=0; i<30; i++) {
    let p = document.createElement('div');
    p.className = 'particle';
    p.style.left = Math.random() * 100 + 'vw';
    p.style.animationDuration = (Math.random() * 3 + 2) + 's';
    p.style.animationDelay = (Math.random() * 2) + 's';
    pContainer.appendChild(p);
  }

  // Liquid Fill logic (100% is top:0%, 0% is top:100%)
  function setLiquid(id, pct, color1) {
    var wave = document.getElementById(id);
    if(!wave) return;
    pct = Math.max(5, Math.min(100, pct)); // 5% min so it doesn't look totally empty
    wave.style.top = (100 - pct) + '%';
    if(color1) {
      wave.style.background = color1;
    }
  }

  function countTo(elId, from, to, suffix, decimals) {
    var el = document.getElementById(elId);
    if (!el) return;
    suffix = suffix || '';
    decimals = decimals || 0;
    var dur = 300;
    var t0 = null;
    function frame(ts) {
      if (!t0) t0 = ts;
      var p = Math.min((ts - t0) / dur, 1);
      var e = 1 - Math.pow(1 - p, 3);
      var v = from + (to - from) * e;
      el.textContent = (decimals > 0 ? v.toFixed(decimals) : Math.round(v)) + suffix;
      if (p < 1) requestAnimationFrame(frame);
      else el.textContent = (decimals > 0 ? to.toFixed(decimals) : Math.round(to)) + suffix;
    }
    requestAnimationFrame(frame);
  }

  function badge(id, text, cls) {
    var el = document.getElementById(id);
    if (!el) return;
    el.textContent = text;
    el.className = 'badge ' + cls;
  }

  function txt(id, v) {
    var el = document.getElementById(id);
    if (el) el.textContent = v;
  }

  function pop(id) {
    var el = document.getElementById(id);
    if (!el) return;
    el.classList.remove('pop');
    void el.offsetWidth;
    el.classList.add('pop');
  }

  function update() {
    fetch('/data', { cache: 'no-store' })
      .then(function(r) { return r.json(); })
      .then(function(d) {
        var soilOk  = d.soilOk  === 1;
        var waterOk = d.waterOk === 1;

        // ── SOIL ──
        if (soilOk) {
          var soil = Math.max(0, Math.min(100, parseInt(d.soil) || 0));
          setLiquid('soilWave', soil, soil < 30 ? 'rgba(255, 51, 102, 0.8)' : (soil > 85 ? 'rgba(255, 170, 0, 0.8)' : 'rgba(0, 240, 255, 0.8)'));
          countTo('soilVal', prev.soil, soil, '');
          txt('qsSoil', soil + '%');
          prev.soil = soil;
          if (soil < 30) { badge('soilBadge', 'Kering', 'badge-err'); }
          else if (soil > 85) { badge('soilBadge', 'Sangat Basah', 'badge-warn'); }
          else { badge('soilBadge', 'Optimal', 'badge-ok'); }
        } else {
          // Sensor belum terpasang di tanah
          setLiquid('soilWave', 0, 'rgba(128, 128, 128, 0.4)');
          txt('soilVal', '--');
          txt('qsSoil', 'N/A');
          badge('soilBadge', 'Belum Terpasang', 'badge-warn');
        }
        txt('soilRaw', String(d.sRaw));
        pop('soilVal');

        // ── TANK — gunakan wPct yang sudah dihitung oleh ESP32 ──
        var dist = parseFloat(d.dist) || 0;
        var tankPct = Math.max(0, Math.min(100, parseInt(d.wPct) || 0));
        setLiquid('tankWave', tankPct, tankPct < 20 ? 'rgba(255, 51, 102, 0.8)' : 'rgba(0, 136, 255, 0.8)');
        countTo('tankPct', prev.tank, tankPct, '');
        txt('qsTank', tankPct + '%');
        txt('tankDist', dist.toFixed(1) + ' cm');
        prev.tank = tankPct;

        if (tankPct < 20) { badge('tankBadge', 'Kritis', 'badge-err'); }
        else if (tankPct < 50) { badge('tankBadge', 'Rendah', 'badge-warn'); }
        else { badge('tankBadge', 'Normal', 'badge-ok'); }
        pop('tankPct');

        // ── REMBA ──
        var raw = parseInt(d.wRaw) || 0;
        if (waterOk) {
          var rPct = Math.round(Math.max(0, Math.min(100, (raw / 4095) * 100)));
          setLiquid('rembaWave', rPct, raw > 500 ? 'rgba(255, 170, 0, 0.8)' : 'rgba(0, 240, 255, 0.8)');
          countTo('rembaVal', prev.remba, raw, '');
          txt('qsRemba', raw > 500 ? 'Ada' : 'Tdk');
          prev.remba = raw;
          if (raw > 2000) { badge('rembaBadge', 'Penuh', 'badge-ok'); txt('rembaStatus', 'Ada Air'); }
          else if (raw > 500) { badge('rembaBadge', 'Sedang', 'badge-warn'); txt('rembaStatus', 'Sedikit'); }
          else { badge('rembaBadge', 'Kering', 'badge-err'); txt('rembaStatus', 'Kering'); }
        } else {
          setLiquid('rembaWave', 0, 'rgba(128, 128, 128, 0.4)');
          txt('rembaVal', '--');
          txt('qsRemba', 'N/A');
          badge('rembaBadge', 'Belum Terpasang', 'badge-warn');
          txt('rembaStatus', 'N/A');
        }
        pop('rembaVal');
      })
      .catch(function(e) {});
  }

  update();
  setInterval(update, INTERVAL);
})();
</script>
</body>
</html>
)rawliteral";

// ─────────────────────────────────────────────────────────────────────────────
//  ULTRASONIC  — 3-sample median for accuracy
// ─────────────────────────────────────────────────────────────────────────────
float readUltrasonicMedian() {
  float s[3];
  int valid = 0;

  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);

    long dur = pulseIn(PIN_ECHO, HIGH, 30000UL); // 30 ms timeout ≈ 500 cm max
    if (dur > 0) {
      float cm = (dur * 0.0343f) / 2.0f;
      if (cm > 1.0f && cm < 400.0f) { // sanity range
        s[valid++] = cm;
      }
    }
    delay(50); // PENTING: delay 50ms antar ping agar sisa gema (echo) suara sebelumnya benar-benar hilang
  }

  if (valid == 0)
    return 400.0f; // Jika sensor menghadap ruang kosong (timeout), anggap jarak maksimal
  if (valid == 1)
    return s[0];
  if (valid == 2)
    return (s[0] + s[1]) * 0.5f;

  // 3 samples → sort → return median
  if (s[0] > s[1]) {
    float t = s[0];
    s[0] = s[1];
    s[1] = t;
  }
  if (s[1] > s[2]) {
    float t = s[1];
    s[1] = s[2];
    s[2] = t;
  }
  if (s[0] > s[1]) {
    float t = s[0];
    s[0] = s[1];
    s[1] = t;
  }
  return s[1];
}

// ─────────────────────────────────────────────────────────────────────────────
//  SOIL  — 5-sample moving average + store global raw
// ─────────────────────────────────────────────────────────────────────────────
void updateSoil() {
  soilBuf[soilBufIdx] = analogRead(PIN_SOIL_ANALOG);
  soilBufIdx = (soilBufIdx + 1) % SOIL_AVG;

  long sum = 0;
  for (int i = 0; i < SOIL_AVG; i++)
    sum += soilBuf[i];
  rawTanahGlobal = (int)(sum / SOIL_AVG);

  // Cek apakah sensor benar-benar terpasang di tanah
  // ADC ≥ 4000 = sensor di udara / tidak terhubung (float high)
  // ADC ≤ 100  = sensor short / tidak terhubung (float low)
  soilSensorValid = (rawTanahGlobal > 100 && rawTanahGlobal < 4000);

  if (soilSensorValid) {
    tanahPersen = (int)map((long)rawTanahGlobal, SOIL_KERING, SOIL_BASAH, 0, 100);
    tanahPersen = constrain(tanahPersen, 0, 100);
  } else {
    tanahPersen = -1; // flag: sensor belum terpasang
  }
}

// ─────────────────────────────────────────────────────────────────────────────
//  SETUP
// ─────────────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  // ADC pins (35, 34) do not need pinMode

  // ── Connect WiFi ──────────────────────────────────────────────
  WiFi.begin(ssid, password);
  Serial.println("\n--- Menghubungkan ke WiFi ---");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print('.');
    attempts++;
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("--- WiFi Terhubung ---");
    Serial.print("IP ESP32 : ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("[WARN] WiFi gagal — sistem jalan tanpa network.");
  }

  // ── Web routes ─────────────────────────────────────────────────
  server.on("/", []() { server.send_P(200, "text/html", index_html); });

  server.on("/data", []() {
    // Build JSON dari nilai global (tidak ada analogRead ulang)
    // wPct = water_level %  — SAMA persis dengan yang dikirim ke Flask
    // soilOk / waterOk = flag apakah sensor terpasang dengan benar
    String j = "{";
    j += "\"dist\":" + String(jarakAirCM, 1) + ',';
    j += "\"wPct\":" + String(pctAirGlobal) + ',';
    j += "\"wRaw\":" + String(waterLevelRaw) + ',';
    j += "\"soil\":" + String(soilSensorValid ? tanahPersen : -1) + ',';
    j += "\"sRaw\":" + String(rawTanahGlobal) + ',';
    j += "\"soilOk\":" + String(soilSensorValid ? 1 : 0) + ',';
    j += "\"waterOk\":" + String(waterAnalogValid ? 1 : 0);
    j += '}';
    server.send(200, "application/json", j);
  });

  server.begin();
  Serial.println("WebServer dimulai.");
}

// ─────────────────────────────────────────────────────────────────────────────
//  LOOP
// ─────────────────────────────────────────────────────────────────────────────
void loop() {
  server.handleClient();

  // ── Baca semua sensor tiap 500 ms ─────────────────────────────
  unsigned long now = millis();
  if (now - lastSensorRead >= 500UL) {
    lastSensorRead = now;

    jarakAirCM = readUltrasonicMedian(); // 3-sample median
    waterLevelRaw = analogRead(PIN_WATER_ANALOG);
    updateSoil(); // 5-sample moving avg, stores rawTanahGlobal

    // Deteksi sensor air analog terpasang
    waterAnalogValid = (waterLevelRaw > 50);

    // Hitung water_level % SEKALI DI SINI — dipakai di /data, Serial, dan POST
    // Flask
    pctAirGlobal = (int)map((long)jarakAirCM, TANK_MAX_CM, batasAmanCM, 0, 100);
    pctAirGlobal = constrain(pctAirGlobal, 0, 100);
  }

  // ── Serial monitor tiap 5 detik ───────────────────────────────
  if (millis() - lastSerial >= 5000UL) {
    lastSerial = millis();
    Serial.println("===== SENSOR DATA =====");
    Serial.printf("IP       : %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("Jarak    : %.1f cm  → water_level: %d%%\n", jarakAirCM,
                  pctAirGlobal);
    Serial.printf("Water    : %d  %s\n", waterLevelRaw,
                  waterAnalogValid ? "[OK]" : "[BELUM TERPASANG]");
    Serial.printf("Tanah    : %s  (raw avg: %d) %s\n",
                  soilSensorValid ? (String(tanahPersen) + "%").c_str() : "N/A",
                  rawTanahGlobal,
                  soilSensorValid ? "[OK]" : "[BELUM TERPASANG]");
    Serial.println("========================");
  }

  // ── Kirim ke Flask tiap 5 detik ───────────────────────────────
  if (millis() - lastKirimFlask >= 5000UL) {
    lastKirimFlask = millis();

    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      http.begin(flaskServerURL);
      http.addHeader("Content-Type", "application/json");
      http.setTimeout(4000); // 4 s timeout jangan blok terlalu lama

      // ── JSON ke Flask — gunakan pctAirGlobal yang SAMA dengan /data dan
      // Serial ──
      //   "soil_moisture" → tanahPersen    (0–100%)
      //   "water_level"   → pctAirGlobal   (0–100%, dari map() di sensor read)
      //   "distance"      → jarakAirCM     (cm, untuk validasi di Python)
      //   "water_raw"     → waterLevelRaw  (ADC 0–4095, cross-check valid)
      //   "soil_raw"      → rawTanahGlobal (ADC rata-rata moving avg)
      String json = "{";
      json += "\"soil_moisture\":" + String(soilSensorValid ? tanahPersen : -1) + ',';
      json += "\"water_level\":" + String(pctAirGlobal) + ',';
      json += "\"distance\":" + String(jarakAirCM, 1) + ',';
      json += "\"water_raw\":" + String(waterLevelRaw) + ',';
      json += "\"soil_raw\":" + String(rawTanahGlobal) + ',';
      json += "\"soil_valid\":" + String(soilSensorValid ? 1 : 0) + ',';
      json += "\"water_analog_valid\":" + String(waterAnalogValid ? 1 : 0);
      json += '}';

      int code = http.POST(json);
      Serial.print("[Flask] -> ");
      if (code > 0) {
        Serial.println("OK (" + String(code) + ") " + http.getString());
      } else {
        Serial.printf("ERROR %d — Periksa IP/port Flask.\n", code);
      }
      http.end();
    } else {
      Serial.println("[Flask] Skip — WiFi tidak terhubung.");
    }
  }
}
