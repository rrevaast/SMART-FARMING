#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>   // ← INI YANG PENTING
#include <DHT.h>

const char* ssid = "Multo";
const char* password = "12345678";

// ⚠️ GANTI IP INI dengan IP laptop Anda (cek via ipconfig)
const char* flaskServerURL = "http://10.85.47.199:5000/api/sensor-data";
unsigned long lastKirimFlask = 0;

#define PIN_TRIG         5
#define PIN_ECHO         18
#define PIN_DHT          4
#define PIN_SOIL_ANALOG  34
#define PIN_SOLENOID     21

#define DHTTYPE DHT22
DHT dht(PIN_DHT, DHTTYPE);

float jarakAirCM = 0.0;
int tanahPersen = 0;
float suhu = 0.0, kelembapan = 0.0;
String statusSolenoid = "TERTUTUP";
const int batasAman = 20;

unsigned long lastDHT = 0;
unsigned long lastSerial = 0;
WebServer server(80);

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>IOT Tembikar | Tekom C</title>
  <style>
    :root { --bg: #EAE6D7; --card: #FFFFFF; --green: #3A5A40; --clay: #A98467; --dark: #2C3528; }
    body { font-family: 'Segoe UI', sans-serif; background: var(--bg); color: var(--dark); padding: 20px; }
    header { text-align: center; border-bottom: 2px solid var(--clay); margin-bottom: 30px; padding-bottom: 10px; }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 1fr)); gap: 20px; max-width: 900px; margin: 0 auto; }
    .card { background: var(--card); border-radius: 15px; padding: 20px; box-shadow: 0 4px 10px rgba(0,0,0,0.05); border-top: 5px solid var(--green); }
    .val { font-size: 32px; font-weight: bold; margin: 10px 0; }
    .raw-box { background: #F4F1EA; padding: 10px; border-radius: 8px; font-family: monospace; font-size: 12px; margin-top: 10px; }
    .badge { padding: 5px 12px; border-radius: 20px; font-size: 12px; font-weight: bold; }
    .on { background: #D4EDDA; color: #155724; }
    .off { background: #F8D7DA; color: #721C24; }
    footer { text-align: center; margin-top: 40px; font-size: 12px; opacity: 0.6; }
  </style>
</head>
<body>
  <header><p>TEKOM C - INFORMATIKA</p><h1>Pottery Monitoring System</h1></header>
  <div class="grid">
    <div class="card">
      <h2>Level Tembikar</h2>
      <div class="val" id="distText">-- cm</div>
      <span id="solBadge" class="badge">Solenoid: --</span>
      <div class="raw-box">JARAK_KE_AIR: <span id="rawDist">0</span> cm<br>BATAS_PENUH: 20 cm</div>
    </div>
    <div class="card">
      <h2>Kelembapan Tanah</h2>
      <div class="val"><span id="soilP">0</span>%</div>
      <div class="raw-box">ADC_RAW: <span id="rawSoil">0</span><br>TYPE: Capacitive v1.2</div>
    </div>
    <div class="card">
      <h2>Udara (DHT22)</h2>
      <div class="val"><span id="temp">0</span>°C | <span id="hum">0</span>%</div>
      <div class="raw-box">TEMP_RAW: <span id="rawTemp">0</span><br>HUM_RAW: <span id="rawHum">0</span></div>
    </div>
  </div>
  <footer>&copy; 2026 Tekom C Project. All Systems Operational.</footer>
  <script>
    function update() {
      fetch('/data').then(r => r.json()).then(d => {
        document.getElementById('distText').innerText = d.dist.toFixed(1) + " cm";
        document.getElementById('rawDist').innerText = d.dist.toFixed(2);
        document.getElementById('soilP').innerText = d.soil;
        document.getElementById('rawSoil').innerText = d.sRaw;
        document.getElementById('temp').innerText = d.t.toFixed(1);
        document.getElementById('hum').innerText = d.h.toFixed(1);
        document.getElementById('rawTemp').innerText = d.t;
        document.getElementById('rawHum').innerText = d.h;
        let b = document.getElementById('solBadge');
        b.innerText = "Solenoid: " + d.sol;
        b.className = d.sol === "MENGISI" ? "badge on" : "badge off";
      });
    }
    setInterval(update, 1000);
  </script>
</body>
</html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_SOLENOID, OUTPUT);
  digitalWrite(PIN_SOLENOID, LOW);
  dht.begin();

  WiFi.begin(ssid, password);
  Serial.println("\n--- MENGHUBUNGKAN KE WIFI ---");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\n--- SISTEM TEKOM C SIAP ---");
  Serial.print("IP ESP32: "); Serial.println(WiFi.localIP());

  server.on("/", []() { server.send(200, "text/html", index_html); });
  server.on("/data", []() {
    String j = "{";
    j += "\"dist\":" + String(jarakAirCM) + ",";
    j += "\"soil\":" + String(tanahPersen) + ",";
    j += "\"sRaw\":" + String(analogRead(PIN_SOIL_ANALOG)) + ",";
    j += "\"t\":" + String(suhu) + ",";
    j += "\"h\":" + String(kelembapan) + ",";
    j += "\"sol\":\"" + statusSolenoid + "\"";
    j += "}";
    server.send(200, "application/json", j);
  });
  server.begin();
}

void loop() {
  server.handleClient();

  // 1. Baca Ultrasonik
  digitalWrite(PIN_TRIG, LOW); delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long dur = pulseIn(PIN_ECHO, HIGH, 30000);
  if (dur > 0) jarakAirCM = (dur * 0.0343) / 2;

  // 2. Logika Solenoid
  if (jarakAirCM > batasAman) {
    digitalWrite(PIN_SOLENOID, HIGH);
    statusSolenoid = "MENGISI";
  } else {
    digitalWrite(PIN_SOLENOID, LOW);
    statusSolenoid = "TERTUTUP";
  }

  // 3. Baca Tanah & DHT22
  tanahPersen = map(analogRead(PIN_SOIL_ANALOG), 3200, 1500, 0, 100);
  tanahPersen = constrain(tanahPersen, 0, 100);
  if (millis() - lastDHT > 2000) {
    lastDHT = millis();
    float st = dht.readTemperature();
    float sh = dht.readHumidity();
    if (!isnan(st)) { suhu = st; kelembapan = sh; }
  }

  // 4. Serial Monitor
  if (millis() - lastSerial > 3000) {
    lastSerial = millis();
    Serial.println("===============================");
    Serial.print("IP ESP32 : "); Serial.println(WiFi.localIP());
    Serial.print("Jarak Air: "); Serial.print(jarakAirCM); Serial.println(" cm");
    Serial.print("Solenoid : "); Serial.println(statusSolenoid);
  }

  // 5. ✅ KIRIM KE FLASK DASHBOARD (setiap 5 detik)
  if (millis() - lastKirimFlask > 5000) {
    lastKirimFlask = millis();
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      http.begin(flaskServerURL);
      http.addHeader("Content-Type", "application/json");

      int pctAir = map((int)jarakAirCM, 60, batasAman, 0, 100);
      pctAir = constrain(pctAir, 0, 100);

      String json = "{";
      json += "\"temperature\":" + String(suhu, 1) + ",";
      json += "\"humidity\":" + String(kelembapan, 1) + ",";
      json += "\"soil_moisture\":" + String(tanahPersen) + ",";
      json += "\"light\":0,";
      json += "\"water_level\":" + String(pctAir);
      json += "}";

      int code = http.POST(json);
      Serial.println("--- KIRIM KE FLASK ---");
      if (code > 0) Serial.println("[OK] Response: " + String(code));
      else Serial.println("[ERROR] Gagal: " + String(code));
      http.end();
    }
  }
}
