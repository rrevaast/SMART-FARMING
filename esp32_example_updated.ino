#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <time.h>
#include <ArduinoJson.h>

// --- Konfigurasi Pin ---
#define RELAY_PIN 26
#define WIFI_LED 2

// --- Konfigurasi WiFi ---
const char* ssid = "Multo";
const char* password = "12345678";

// --- Server Flask Backend ---
const char* backendServer = "http://192.168.x.x:5000"; // Ubah dengan IP PC Anda
const char* apiKey = ""; // Opsional untuk keamanan

WebServer server(80);

// --- Variabel Kontrol ---
bool relayStatus = false;
bool isAutoActive = false;
int setHour = 7;
int setMinute = 0;
unsigned long startWaterMillis = 0;
const long waterDuration = 90000; // 90 detik
int lastTriggerMinute = -1;

const long gmtOffset_sec = 28800; // WITA (UTC+8)
const int daylightOffset_sec = 0;

// --- Variabel untuk Sinkronisasi dengan Backend ---
unsigned long lastBackendSync = 0;
const long syncInterval = 10000; // Setiap 10 detik


void updateRelay(bool state) {
    relayStatus = state;
    digitalWrite(RELAY_PIN, state ? HIGH : LOW);
    Serial.println(state ? ">> RELAY: ON" : ">> RELAY: OFF");
    
    // Kirim status ke backend
    sendIrrigationLog(state);
}

void sendIrrigationLog(bool status) {
    """
    Kirim log irigasi ke Flask backend
    """
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi tidak terhubung, skip log");
        return;
    }
    
    HTTPClient http;
    DynamicJsonDocument doc(256);
    
    doc["relay_status"] = status;
    doc["trigger_type"] = isAutoActive ? "schedule" : "manual";
    doc["duration"] = waterDuration / 1000; // Convert ke detik
    
    String payload;
    serializeJson(doc, payload);
    
    String url = String(backendServer) + "/api/irrigation/log";
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    
    int httpCode = http.POST(payload);
    if (httpCode == 201 || httpCode == 200) {
        Serial.println("[LOG] Kirim log ke backend: SUCCESS");
    } else {
        Serial.println("[LOG] Kirim log ke backend: FAILED (" + String(httpCode) + ")");
    }
    http.end();
}

void syncWithBackend() {
    """
    Sinkronisasi status dengan backend Flask
    """
    if (WiFi.status() != WL_CONNECTED) return;
    
    HTTPClient http;
    String url = String(backendServer) + "/api/irrigation/status";
    
    http.begin(url);
    int httpCode = http.GET();
    
    if (httpCode == 200) {
        String payload = http.getString();
        DynamicJsonDocument doc(512);
        deserializeJson(doc, payload);
        
        // Update jadwal dari backend
        setHour = doc["schedule_hour"];
        setMinute = doc["schedule_minute"];
        
        Serial.print("[SYNC] Jadwal diperbarui: ");
        Serial.print(setHour);
        Serial.print(":");
        Serial.println(setMinute);
    } else {
        Serial.println("[SYNC] Gagal sinkronisasi (" + String(httpCode) + ")");
    }
    
    http.end();
}

// --- Dashboard UI Modern ---
void handleRoot() {
    String ipStr = WiFi.localIP().toString();
    String backendIp = String(backendServer);
    
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
    <meta charset="utf-8">
    <title>Sistem Irigasi Otomatis</title>
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css">
    <style>
        :root { 
            --primary: #00d2ff; 
            --secondary: #3a7bd5; 
            --success: #2ecc71; 
            --danger: #e74c3c;
            --warning: #f39c12;
            --dark-bg: #1a1a2e;
            --card-bg: #16213e;
            --text-main: #ecf0f1;
            --text-muted: #bdc3c7;
        }
        
        * { margin: 0; padding: 0; box-sizing: border-box; }
        
        body { 
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, var(--dark-bg) 0%, #0f3460 100%);
            color: var(--text-main);
            padding: 20px;
            min-height: 100vh;
        }
        
        .container { 
            max-width: 1200px; 
            margin: 0 auto;
        }
        
        .page-header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 30px;
            padding: 0 10px;
        }
        
        .header-title h1 {
            font-size: 28px;
            font-weight: 700;
            margin-bottom: 5px;
            letter-spacing: -0.5px;
        }
        
        .header-title p {
            color: var(--text-muted);
            font-size: 13px;
        }
        
        .sync-badge {
            display: inline-flex;
            align-items: center;
            gap: 8px;
            background: rgba(46, 204, 113, 0.2);
            border: 1px solid rgba(46, 204, 113, 0.5);
            padding: 8px 16px;
            border-radius: 24px;
            font-size: 12px;
            font-weight: 600;
            color: #2ecc71;
        }
        
        .sync-dot {
            width: 8px;
            height: 8px;
            background: #2ecc71;
            border-radius: 50%;
            animation: pulse 2s infinite;
        }
        
        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.5; }
        }
        
        .grid-2 {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 20px;
            margin-bottom: 20px;
        }
        
        @media (max-width: 768px) {
            .grid-2 { grid-template-columns: 1fr; }
        }
        
        .card {
            background: var(--card-bg);
            border-radius: 16px;
            border: 1px solid rgba(255, 255, 255, 0.1);
            padding: 20px;
            box-shadow: 0 8px 32px rgba(0, 0, 0, 0.3);
            backdrop-filter: blur(10px);
        }
        
        .card-header {
            display: flex;
            align-items: center;
            justify-content: space-between;
            margin-bottom: 16px;
        }
        
        .card-title {
            display: flex;
            align-items: center;
            gap: 10px;
            font-size: 16px;
            font-weight: 600;
        }
        
        .card-icon {
            width: 32px;
            height: 32px;
            background: rgba(0, 210, 255, 0.2);
            border-radius: 8px;
            display: flex;
            align-items: center;
            justify-content: center;
            color: var(--primary);
        }
        
        /* Status Pompa Card */
        .status-display {
            text-align: center;
            margin: 20px 0;
        }
        
        .status-indicator {
            width: 120px;
            height: 120px;
            border-radius: 50%;
            display: flex;
            align-items: center;
            justify-content: center;
            margin: 0 auto 20px;
            font-size: 48px;
            font-weight: bold;
            box-shadow: 0 0 30px rgba(46, 204, 113, 0.3);
        }
        
        .status-indicator.on {
            background: rgba(46, 204, 113, 0.2);
            border: 2px solid #2ecc71;
            color: #2ecc71;
        }
        
        .status-indicator.off {
            background: rgba(231, 76, 60, 0.2);
            border: 2px solid #e74c3c;
            color: #e74c3c;
        }
        
        .status-text {
            font-size: 24px;
            font-weight: 700;
            margin-bottom: 12px;
        }
        
        .btn-group {
            display: flex;
            gap: 12px;
        }
        
        .btn {
            flex: 1;
            padding: 12px 20px;
            border: none;
            border-radius: 8px;
            font-weight: 600;
            cursor: pointer;
            font-size: 14px;
            transition: all 0.3s ease;
            display: flex;
            align-items: center;
            justify-content: center;
            gap: 8px;
            color: white;
        }
        
        .btn:hover {
            transform: translateY(-2px);
            box-shadow: 0 8px 16px rgba(0, 0, 0, 0.3);
        }
        
        .btn-on {
            background: linear-gradient(135deg, #2ecc71 0%, #27ae60 100%);
        }
        
        .btn-off {
            background: linear-gradient(135deg, #e74c3c 0%, #c0392b 100%);
        }
        
        /* Schedule Card */
        .schedule-inputs {
            display: flex;
            justify-content: center;
            align-items: center;
            gap: 12px;
            margin-bottom: 16px;
        }
        
        .input-group {
            text-align: center;
        }
        
        .input-label {
            display: block;
            font-size: 11px;
            color: var(--text-muted);
            margin-bottom: 6px;
            text-transform: uppercase;
            letter-spacing: 0.5px;
        }
        
        input[type="number"] {
            width: 70px;
            padding: 10px;
            background: rgba(255, 255, 255, 0.08);
            border: 1px solid rgba(255, 255, 255, 0.15);
            border-radius: 8px;
            color: var(--text-main);
            font-size: 18px;
            font-weight: 600;
            text-align: center;
            transition: all 0.3s ease;
        }
        
        input[type="number"]:focus {
            outline: none;
            background: rgba(255, 255, 255, 0.12);
            border-color: var(--primary);
            box-shadow: 0 0 12px rgba(0, 210, 255, 0.2);
        }
        
        .separator {
            font-size: 24px;
            color: var(--primary);
            font-weight: bold;
            height: 42px;
            display: flex;
            align-items: center;
        }
        
        .btn-save {
            width: 100%;
            background: linear-gradient(135deg, var(--secondary) 0%, #2a5ba3 100%);
            padding: 12px 16px;
            border-radius: 8px;
            margin-bottom: 12px;
        }
        
        .schedule-display {
            text-align: center;
            padding: 12px;
            background: rgba(0, 210, 255, 0.1);
            border-radius: 8px;
            border: 1px solid rgba(0, 210, 255, 0.2);
            font-size: 13px;
            color: var(--primary);
        }
        
        .schedule-display strong {
            font-size: 18px;
            display: block;
            margin-top: 4px;
        }
        
        /* Stats Grid */
        .stats-grid {
            display: grid;
            grid-template-columns: repeat(4, 1fr);
            gap: 12px;
            margin-bottom: 20px;
        }
        
        @media (max-width: 768px) {
            .stats-grid { grid-template-columns: repeat(2, 1fr); }
        }
        
        .stat-card {
            background: rgba(255, 255, 255, 0.05);
            border: 1px solid rgba(255, 255, 255, 0.1);
            padding: 16px;
            border-radius: 12px;
            text-align: center;
        }
        
        .stat-value {
            font-size: 28px;
            font-weight: 700;
            margin-bottom: 4px;
            color: var(--primary);
        }
        
        .stat-label {
            font-size: 12px;
            color: var(--text-muted);
            text-transform: uppercase;
            letter-spacing: 0.5px;
        }
        
        /* History Table */
        .section-title {
            font-size: 16px;
            font-weight: 600;
            margin-bottom: 16px;
            display: flex;
            align-items: center;
            gap: 10px;
        }
        
        table {
            width: 100%;
            border-collapse: collapse;
            font-size: 13px;
        }
        
        thead {
            background: rgba(0, 210, 255, 0.05);
            border-bottom: 2px solid rgba(0, 210, 255, 0.2);
        }
        
        th {
            padding: 12px;
            text-align: left;
            color: var(--primary);
            font-weight: 600;
            text-transform: uppercase;
            font-size: 11px;
            letter-spacing: 0.5px;
        }
        
        td {
            padding: 12px;
            border-bottom: 1px solid rgba(255, 255, 255, 0.05);
        }
        
        tr:hover {
            background: rgba(0, 210, 255, 0.05);
        }
        
        .status-badge {
            padding: 4px 10px;
            border-radius: 6px;
            font-size: 11px;
            font-weight: 600;
            text-transform: uppercase;
            letter-spacing: 0.5px;
        }
        
        .status-badge.on {
            background: rgba(46, 204, 113, 0.2);
            color: #2ecc71;
        }
        
        .status-badge.off {
            background: rgba(231, 76, 60, 0.2);
            color: #e74c3c;
        }
        
        .empty-message {
            text-align: center;
            padding: 30px;
            color: var(--text-muted);
            font-size: 14px;
        }
        
        .device-info {
            font-size: 11px;
            color: var(--text-muted);
            padding: 12px;
            background: rgba(255, 255, 255, 0.03);
            border-radius: 8px;
            margin-bottom: 16px;
            border-left: 3px solid var(--primary);
        }
        
        .device-info strong {
            color: var(--text-main);
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="page-header">
            <div class="header-title">
                <h1>🚰 Sistem Irigasi Otomatis</h1>
                <p>Smart Irrigation System</p>
            </div>
            <div class="sync-badge">
                <div class="sync-dot"></div>
                <span id="sync-status">SYNC</span>
            </div>
        </div>
        
        <div class="device-info">
            <strong>📡 Local IP:</strong> )rawliteral" + ipStr + R"rawliteral(<br>
            <strong>🕐 Waktu:</strong> <span id="time-display">--:--:--</span>
        </div>
        
        <!-- Control & Schedule Row -->
        <div class="grid-2">
            <!-- Status Pompa -->
            <div class="card">
                <div class="card-header">
                    <div class="card-title">
                        <div class="card-icon">
                            <i class="fas fa-droplet"></i>
                        </div>
                        Status Pompa Irigasi
                    </div>
                </div>
                
                <div class="status-display">
                    <div class="status-indicator off" id="statusIndicator">
                        🟢
                    </div>
                    <div class="status-text" id="statusText">STANDBY</div>
                </div>
                
                <div class="btn-group">
                    <button class="btn btn-on" onclick="sendCmd('on')">
                        <i class="fas fa-power-off"></i> NYALAKAN
                    </button>
                    <button class="btn btn-off" onclick="sendCmd('off')">
                        <i class="fas fa-stop"></i> MATIKAN
                    </button>
                </div>
            </div>
            
            <!-- Schedule Setup -->
            <div class="card">
                <div class="card-header">
                    <div class="card-title">
                        <div class="card-icon">
                            <i class="fas fa-clock"></i>
                        </div>
                        Penjadwalan Otomatis
                    </div>
                </div>
                
                <div class="schedule-inputs">
                    <div class="input-group">
                        <label class="input-label">Jam</label>
                        <input type="number" id="h" min="0" max="23" placeholder="07">
                    </div>
                    <div class="separator">:</div>
                    <div class="input-group">
                        <label class="input-label">Menit</label>
                        <input type="number" id="m" min="0" max="59" placeholder="00">
                    </div>
                </div>
                
                <button class="btn btn-save" onclick="saveJadwal()">
                    <i class="fas fa-floppy-disk"></i> SIMPAN JADWAL
                </button>
                
                <div class="schedule-display">
                    <div>Jadwal Aktif</div>
                    <strong id="schedText">--:--</strong>
                </div>
            </div>
        </div>
        
        <!-- Statistics -->
        <div class="card" style="margin-bottom: 20px;">
            <div class="section-title">
                <i class="fas fa-chart-simple" style="color: var(--primary);"></i>
                Statistik Irigasi Hari Ini
            </div>
            
            <div class="stats-grid">
                <div class="stat-card">
                    <div class="stat-value" id="stat-total-triggers">0</div>
                    <div class="stat-label">Total Trigger</div>
                </div>
                <div class="stat-card">
                    <div class="stat-value" id="stat-total-on">0</div>
                    <div class="stat-label">Nyala</div>
                </div>
                <div class="stat-card">
                    <div class="stat-value" id="stat-total-off">0</div>
                    <div class="stat-label">Mati</div>
                </div>
                <div class="stat-card">
                    <div class="stat-value" id="stat-total-duration">0</div>
                    <div class="stat-label">Detik Aktif</div>
                </div>
            </div>
        </div>
        
        <!-- History -->
        <div class="card">
            <div class="section-title">
                <i class="fas fa-history" style="color: var(--primary);"></i>
                Riwayat Aktivitas Irigasi (5 Terakhir)
            </div>
            
            <table>
                <thead>
                    <tr>
                        <th>Waktu</th>
                        <th>Status</th>
                        <th>Tipe</th>
                        <th>Durasi</th>
                    </tr>
                </thead>
                <tbody id="historyTable">
                    <tr>
                        <td colspan="4" class="empty-message">Belum ada data irigasi</td>
                    </tr>
                </tbody>
            </table>
        </div>
    </div>

    <script>
        const BACKEND_URL = location.href.split(':')[0] + ':' + location.href.split(':')[1] + ':5000';
        let updateInterval;
        
        // Update waktu setiap detik
        function updateTime() {
            const now = new Date();
            const timeStr = String(now.getHours()).padStart(2, '0') + ':' + 
                           String(now.getMinutes()).padStart(2, '0') + ':' + 
                           String(now.getSeconds()).padStart(2, '0');
            document.getElementById('time-display').textContent = timeStr;
        }
        
        async function updateData() {
            try {
                // Ambil status dari backend
                const statusRes = await fetch(BACKEND_URL + '/api/irrigation/status');
                const statusData = await statusRes.json();
                
                // Update status indikator
                const indicator = document.getElementById('statusIndicator');
                const statusText = document.getElementById('statusText');
                
                if (statusData.relay_status) {
                    indicator.classList.remove('off');
                    indicator.classList.add('on');
                    indicator.textContent = '🔴';
                    statusText.textContent = 'MENYIRAM';
                } else {
                    indicator.classList.remove('on');
                    indicator.classList.add('off');
                    indicator.textContent = '🟢';
                    statusText.textContent = 'STANDBY';
                }
                
                // Update jadwal display
                const hDisplay = String(statusData.schedule_hour).padStart(2, '0');
                const mDisplay = String(statusData.schedule_minute).padStart(2, '0');
                document.getElementById('schedText').textContent = `${hDisplay}:${mDisplay}`;
                
                // Update input fields
                document.getElementById('h').value = statusData.schedule_hour;
                document.getElementById('m').value = statusData.schedule_minute;
                
                // Ambil statistik
                const statsRes = await fetch(BACKEND_URL + '/api/irrigation/stats/today');
                const statsData = await statsRes.json();
                
                document.getElementById('stat-total-triggers').textContent = statsData.total_trigger || '0';
                document.getElementById('stat-total-on').textContent = statsData.total_on || '0';
                document.getElementById('stat-total-off').textContent = statsData.total_off || '0';
                document.getElementById('stat-total-duration').textContent = statsData.total_duration_seconds || '0';
                
                // Ambil history
                const historyRes = await fetch(BACKEND_URL + '/api/irrigation/history?limit=5');
                const historyData = await historyRes.json();
                
                const tbody = document.getElementById('historyTable');
                if (!historyData || historyData.length === 0) {
                    tbody.innerHTML = '<tr><td colspan="4" class="empty-message">Belum ada data irigasi</td></tr>';
                } else {
                    tbody.innerHTML = historyData.map(item => {
                        const date = new Date(item.created_at);
                        const timeStr = date.toLocaleTimeString('id-ID');
                        const status = item.relay_status ? '✓ ON' : '✗ OFF';
                        const statusClass = item.relay_status ? 'on' : 'off';
                        const duration = item.duration ? item.duration + 's' : '-';
                        
                        return `
                            <tr>
                                <td>${timeStr}</td>
                                <td><span class="status-badge ${statusClass}">${status}</span></td>
                                <td>${item.trigger_type || '-'}</td>
                                <td>${duration}</td>
                            </tr>
                        `;
                    }).join('');
                }
                
                // Update sync status
                document.getElementById('sync-status').textContent = 'SYNC';
                
            } catch(e) {
                console.error('Error:', e);
                document.getElementById('sync-status').textContent = 'ERROR';
            }
        }
        
        async function sendCmd(action) {
            const endpoint = action === 'on' ? '/api/irrigation/on' : '/api/irrigation/off';
            try {
                const response = await fetch(BACKEND_URL + endpoint, { method: 'POST' });
                if (response.ok) {
                    setTimeout(updateData, 500);
                }
            } catch(e) {
                alert('❌ Gagal mengirim perintah: ' + e.message);
            }
        }
        
        async function saveJadwal() {
            const h = parseInt(document.getElementById('h').value);
            const m = parseInt(document.getElementById('m').value);
            
            if (isNaN(h) || isNaN(m) || h < 0 || h > 23 || m < 0 || m > 59) {
                alert('⚠️ Masukkan jam (0-23) dan menit (0-59) yang valid!');
                return;
            }
            
            try {
                const response = await fetch(BACKEND_URL + '/api/irrigation/schedule', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({ hour: h, minute: m, is_active: true })
                });
                
                if (response.ok) {
                    alert(`✅ Jadwal disimpan untuk ${String(h).padStart(2, '0')}:${String(m).padStart(2, '0')}`);
                    updateData();
                }
            } catch(e) {
                alert('❌ Gagal menyimpan jadwal: ' + e.message);
            }
        }
        
        // Initialize on load
        window.addEventListener('DOMContentLoaded', () => {
            updateTime();
            updateData();
            setInterval(updateTime, 1000);
            setInterval(updateData, 3000);
        });
    </script>
</body>
</html>)rawliteral";
    server.send(200, "text/html", html);
}

// --- Backward Compatibility: Endpoint /data untuk legacy dashboard ---
void handleData() {
    struct tm ti;
    if(!getLocalTime(&ti)) { 
        server.send(200, "application/json", "{}"); 
        return; 
    }
    
    String j = "{";
    j += "\"rel\":" + String(relayStatus) + ",";
    j += "\"h\":" + String(ti.tm_hour) + ",";
    j += "\"m\":" + String(ti.tm_min) + ",";
    j += "\"sh\":" + String(setHour) + ",";
    j += "\"sm\":" + String(setMinute) + "}";
    server.send(200, "application/json", j);
}

// --- Setup & Loop ---
void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n\n=== SMART IRRIGATION SYSTEM ===");
    Serial.println("Starting initialization...");
    
    pinMode(RELAY_PIN, OUTPUT);
    pinMode(WIFI_LED, OUTPUT);
    updateRelay(false);

    // Koneksi WiFi
    Serial.print("Connecting to WiFi... ");
    WiFi.begin(ssid, password);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        digitalWrite(WIFI_LED, !digitalRead(WIFI_LED));
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        digitalWrite(WIFI_LED, HIGH);
        Serial.println("\n✅ WiFi Connected!");
        Serial.println("IP Address: " + WiFi.localIP().toString());
    } else {
        Serial.println("\n❌ WiFi Connection Failed!");
        digitalWrite(WIFI_LED, LOW);
    }

    // Setup NTP Time
    configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org");
    Serial.println("NTP Time Configured (WITA UTC+8)");

    // Setup Web Routes
    server.on("/", handleRoot);
    server.on("/data", handleData);
    
    // Manual ON
    server.on("/on", []() { 
        isAutoActive = false;
        updateRelay(true); 
        server.send(200, "text/plain", "Relay ON");
    });
    
    // Manual OFF
    server.on("/off", []() { 
        isAutoActive = false;
        updateRelay(false); 
        server.send(200, "text/plain", "Relay OFF");
    });

    // Set Schedule
    server.on("/set", []() {
        setHour = server.arg("h").toInt();
        setMinute = server.arg("m").toInt();
        lastTriggerMinute = -1;
        server.send(200, "text/plain", "Schedule updated");
        Serial.print("Schedule updated: ");
        Serial.print(setHour);
        Serial.print(":");
        Serial.println(setMinute);
    });

    server.begin();
    Serial.println("Web Server started on port 80");
    Serial.println("===============================\n");
}

void loop() {
    server.handleClient();

    // === Cek Waktu untuk Jadwal ===
    static unsigned long lastTimeCheck = 0;
    if (millis() - lastTimeCheck > 5000) {
        lastTimeCheck = millis();
        struct tm ti;
        if (getLocalTime(&ti)) {
            // Trigger Jadwal
            if (ti.tm_hour == setHour && ti.tm_min == setMinute) {
                if (lastTriggerMinute != ti.tm_min) {
                    Serial.println("\n>>>> JADWAL TRIGGER! Memulai irigasi...");
                    updateRelay(true);
                    isAutoActive = true;
                    startWaterMillis = millis();
                    lastTriggerMinute = ti.tm_min;
                }
            }
        }
    }

    // === Timer Otomatis ===
    if (isAutoActive) {
        if (millis() - startWaterMillis >= waterDuration) {
            Serial.println(">>>> DURASI IRIGASI SELESAI! Menghentikan pompa...\n");
            updateRelay(false);
            isAutoActive = false;
        }
    }
    
    // === Sinkronisasi dengan Backend ===
    if (millis() - lastBackendSync > syncInterval) {
        lastBackendSync = millis();
        syncWithBackend();
    }
}
