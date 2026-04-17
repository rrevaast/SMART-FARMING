# 🚰 Smart Irrigation System - Integration Guide

## Ringkasan Integrasi
Sistem irigasi otomatis ESP32 telah diintegrasikan dengan aplikasi Smart Agriculture Flask Anda. Berikut adalah panduan lengkap untuk setup dan penggunaan.

---

## 📋 File yang Ditambahkan/Dimodifikasi

### 1. **Model Baru** → `models/irrigation.py`
Model untuk mengelola data irigasi dengan fungsi:
- `save_irrigation_log()` - Menyimpan log setiap aksi irigasi
- `get_current_irrigation_status()` - Ambil status pompa terkini
- `save_irrigation_schedule()` - Simpan jadwal irigasi
- `get_current_schedule()` - Ambil jadwal aktif
- `get_irrigation_history()` - Riwayat irigasi
- `get_today_irrigation_stats()` - Statistik harian

### 2. **Database Schema** → `schema.sql` (Updated)
Dua tabel baru ditambahkan:
```sql
-- Tabel Log Irigasi
CREATE TABLE irrigation_logs (
    id INT AUTO_INCREMENT PRIMARY KEY,
    device_id VARCHAR(50),
    relay_status BOOLEAN,
    trigger_type VARCHAR(50),
    duration INT,
    created_at TIMESTAMP
);

-- Tabel Jadwal Irigasi
CREATE TABLE irrigation_schedules (
    id INT PRIMARY KEY,
    schedule_hour INT,
    schedule_minute INT,
    is_active BOOLEAN
);
```

### 3. **API Endpoints** → `routes/api.py` (Updated)
Endpoint baru untuk kontrol irigasi:

| Endpoint | Method | Fungsi |
|----------|--------|--------|
| `/api/irrigation/on` | POST | Nyalakan pompa manual |
| `/api/irrigation/off` | POST | Matikan pompa manual |
| `/api/irrigation/status` | GET | Ambil status + jadwal |
| `/api/irrigation/schedule` | POST | Set jadwal irigasi |
| `/api/irrigation/log` | POST | ESP32 melaporkan aksi |
| `/api/irrigation/history` | GET | Riwayat irigasi |
| `/api/irrigation/stats/today` | GET | Statistik hari ini |

### 4. **ESP32 Firmware** → `esp32_example_updated.ino`
Kode Arduino yang sudah updated dengan:
- Koneksi HTTPClient ke Flask backend
- Sinkronisasi jadwal real-time
- Reporting status ke database
- Dashboard web lokal yang lebih baik

### 5. **UI Dashboard** → `templates/irrigation_panel.html`
Panel irigasi yang dapat ditambahkan ke dashboard utama dengan:
- Kontrol ON/OFF real-time
- Setup jadwal
- Statistik harian
- Riwayat aktivitas

---

## 🔧 Setup & Instalasi

### Step 1: Update Database
```bash
# Login ke MySQL
mysql -u root -p

# Jalankan schema baru
source schema.sql;
```

Atau jika sudah ada database, jalankan hanya query baru:
```sql
USE smart_agriculture;

CREATE TABLE IF NOT EXISTS irrigation_logs (
    id INT AUTO_INCREMENT PRIMARY KEY,
    device_id VARCHAR(50) DEFAULT 'ESP32-RELAY-001',
    relay_status BOOLEAN NOT NULL,
    trigger_type VARCHAR(50) NOT NULL,
    duration INT,
    scheduled_time TIME,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_created_at (created_at),
    INDEX idx_relay_status (relay_status)
);

CREATE TABLE IF NOT EXISTS irrigation_schedules (
    id INT PRIMARY KEY DEFAULT 1,
    schedule_hour INT NOT NULL,
    schedule_minute INT NOT NULL,
    is_active BOOLEAN DEFAULT TRUE,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT single_schedule CHECK (id = 1)
);
```

### Step 2: Update Dashboard HTML
Tambahkan baris ini di `templates/dashboard.html` sebelum `{% endblock %}`:
```html
{% include "irrigation_panel.html" %}
```

Atau jika dashboard.html sudah ada struktur spesifik, copy-paste bagian `<div class="irrigation-section">` ke file dashboard.

### Step 3: Setup Arduino IDE
1. Download kode dari `esp32_example_updated.ino`
2. Install libraries yang diperlukan:
   - WiFi.h (built-in)
   - WebServer.h (built-in)
   - HTTPClient.h (built-in)
   - ArduinoJson.h (Library Manager → Benoit Blanchon)

3. Konfigurasi parameter penting:
```cpp
// WiFi
const char* ssid = "Multo";
const char* password = "12345678";

// Backend Server - UBAH IP SESUAI PC ANDA!
const char* backendServer = "http://192.168.x.x:5000";
```

4. Konfigurasi Pin & Durasi:
```cpp
#define RELAY_PIN 26           // GPIO pin untuk relay
#define WIFI_LED 2             // GPIO pin untuk LED WiFi
const long waterDuration = 90000; // Durasi nyala (ms) = 90 detik
```

---

## 🚀 Cara Kerja Sistem

### Kontrol Manual (dari Web Dashboard)
```
User klik "NYALAKAN"
    ↓
Browser: POST /api/irrigation/on
    ↓
Flask: save_irrigation_log(relay_status=True, trigger_type='manual_on')
    ↓
SocketIO emit 'irrigation_status_update'
    ↓
Dashboard update real-time
```

### Kontrol Jadwal (Otomatis)
```
ESP32: Cek waktu setiap 5 detik
    ↓
Waktu cocok dengan jadwal (setHour:setMinute)
    ↓
ESP32: digitalWrite(RELAY_PIN, HIGH) → Pompa ON
    ↓
ESP32: POST /api/irrigation/log
    ↓
Database: Log tersimpan
    ↓
Setelah waterDuration (90s): digitalWrite(RELAY_PIN, LOW) → Pompa OFF
```

### Sinkronisasi Jadwal
```
ESP32: GET /api/irrigation/status setiap 10 detik
    ↓
Terima schedule_hour & schedule_minute dari backend
    ↓
Update variabel setHour dan setMinute
    ↓
Gunakan jadwal terbaru untuk trigger
```

---

## 📡 API Request/Response Examples

### 1. Kontrol Pompa - ON
```
POST /api/irrigation/on
Content-Type: application/json

Response (200):
{
  "status": "success",
  "message": "Pompa irigasi dinyalakan"
}
```

### 2. Set Jadwal Irigasi
```
POST /api/irrigation/schedule
Content-Type: application/json

Body:
{
  "hour": 7,
  "minute": 30,
  "is_active": true
}

Response (200):
{
  "status": "success",
  "message": "Jadwal irigasi diatur untuk 07:30",
  "schedule": {
    "hour": 7,
    "minute": 30,
    "is_active": true
  }
}
```

### 3. Ambil Status
```
GET /api/irrigation/status

Response (200):
{
  "relay_status": false,
  "trigger_type": "manual_off",
  "last_update": "2026-04-13T10:30:45",
  "schedule_hour": 7,
  "schedule_minute": 30,
  "schedule_active": true
}
```

### 4. ESP32 Kirim Log
```
POST /api/irrigation/log
Content-Type: application/json

Body:
{
  "relay_status": true,
  "trigger_type": "schedule",
  "duration": 90
}

Response (201):
{
  "status": "success",
  "message": "Log irigasi tersimpan"
}
```

### 5. Ambil Riwayat
```
GET /api/irrigation/history?limit=10

Response (200):
[
  {
    "id": 42,
    "relay_status": true,
    "trigger_type": "schedule",
    "duration": 90,
    "created_at": "2026-04-13T07:30:00"
  },
  ...
]
```

### 6. Ambil Statistik Harian
```
GET /api/irrigation/stats/today

Response (200):
{
  "total_trigger": 5,
  "total_on": 5,
  "total_off": 5,
  "total_duration_seconds": 450
}
```

---

## ⚙️ Konfigurasi Penting

### ESP32 - Arduino IDE
**Lokasi:** Baris 1-30 di `esp32_example_updated.ino`

```cpp
// 1. PIN CONFIGURATION
#define RELAY_PIN 26    // Pin relay pompa
#define WIFI_LED 2      // Pin LED WiFi status

// 2. WiFi Configuration
const char* ssid = "Multo";
const char* password = "12345678";

// 3. Backend Server - WAJIB UBAH
const char* backendServer = "http://192.168.1.100:5000";
// Contoh: Jika PC Anda IP 192.168.1.100, gunakan IP tersebut

// 4. Timing Configuration
const long waterDuration = 90000;     // 90 detik (ubah sesuai kebutuhan)
const long syncInterval = 10000;      // Sinkronisasi setiap 10 detik
```

### Flask Backend - config.py
Pastikan configuration sudah benar:
```python
# config.py
class Config:
    # Database
    DB_HOST = 'localhost'
    DB_PORT = 3306
    DB_USER = 'root'
    DB_PASSWORD = 'your_password'
    DB_NAME = 'smart_agriculture'
    
    # Server
    DEBUG = True
    SECRET_KEY = 'your-secret-key'
    
    # Alert thresholds
    ALERT_THRESHOLDS = {
        'soil_moisture_low': 30,
        'temperature_high': 35,
        'water_level_low': 20,
        'humidity_low': 40
    }
```

---

## 🐛 Troubleshooting

### ESP32 Tidak Bisa Terhubung ke Backend
**Problem:** `[SYNC] Gagal sinkronisasi (0)`

**Solusi:**
1. Cek IP PC Anda: `ipconfig` (Windows) atau `ifconfig` (Linux)
2. Update `backendServer = "http://192.168.x.x:5000"` dengan IP yang benar
3. Pastikan WiFi sama
4. Test ping ke backend dari Android device: `ping your-pc-ip`

### Jadwal Tidak Jalan
**Problem:** Pompa tidak nyala pada waktu yang dijadwalkan

**Solusi:**
1. Cek Serial Monitor: Lihat apakah waktu ESP32 terselaraskan
2. Pastikan NTP sudah sync: `configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org")`
3. Cek database: `SELECT * FROM irrigation_schedules;`
4. Cek log irigasi: `SELECT * FROM irrigation_logs ORDER BY created_at DESC LIMIT 5;`

### Dashboard Tidak Menampilkan Irigasi
**Problem:** Panel `irrigation_panel.html` tidak muncul

**Solusi:**
1. Cek apakah sudah diinclude di dashboard.html
2. Cek browser console (F12) untuk error JavaScript
3. Pastikan API endpoint bisa diakses: `http://localhost:5000/api/irrigation/status`

### API Response Error 400
**Problem:** `{"error": "Missing required fields"}`

**Solusi:**
1. Pastikan JSON body lengkap dan format benar
2. Gunakan Content-Type: application/json
3. Contoh cURL testing:
```bash
curl -X POST http://localhost:5000/api/irrigation/schedule \
  -H "Content-Type: application/json" \
  -d '{"hour": 7, "minute": 30, "is_active": true}'
```

---

## 📊 Monitoring & Logging

### Cek Status Real-time di Database
```sql
USE smart_agriculture;

-- Status terkini
SELECT * FROM irrigation_logs ORDER BY created_at DESC LIMIT 1;

-- Jadwal aktif
SELECT * FROM irrigation_schedules WHERE is_active = TRUE;

-- Statistik hari ini
SELECT 
  COUNT(*) as total_trigger,
  SUM(CASE WHEN relay_status = 1 THEN 1 ELSE 0 END) as total_on,
  SUM(duration) as total_duration
FROM irrigation_logs
WHERE DATE(created_at) = CURDATE();
```

### Monitor Log dari Flask Terminal
Ketika menjalankan `python app.py`, Anda akan melihat output seperti:
```
[IRRIGATION] POST /api/irrigation/log ← Pompa dinyalakan
[IRRIGATION] GET /api/irrigation/status ← Status diminta
[SOCKET.IO] new_sensor_data ← Data tersinkronisasi
```

---

## 🔐 Keamanan (Opsional untuk Development)

### Tambahkan API Key Authentication
**Modify:** `routes/api.py`
```python
@api_bp.route('/irrigation/on', methods=['POST'])
def irrigation_on():
    api_key = request.headers.get('X-API-Key')
    if not api_key or api_key != Config.IRRIGATION_API_KEY:
        return jsonify({"error": "Unauthorized"}), 401
    
    # ... existing code
```

**ESP32 Side:**
```cpp
http.addHeader("X-API-Key", "your_secret_key_here");
```

---

## 🎯 Checklist Setup Lengkap

- [ ] Database schema di-update dengan tabel irigasi
- [ ] `models/irrigation.py` sudah di-copy ke folder `models/`
- [ ] `routes/api.py` sudah di-update dengan endpoint irigasi
- [ ] `irrigation_panel.html` sudah di-include di `dashboard.html`
- [ ] Arduino IDE sudah install ArduinoJson library
- [ ] `esp32_example_updated.ino` sudah di-edit:
  - [ ] IP backend diubah ke IP PC
  - [ ] WiFi SSID & password sesuai
  - [ ] Pin relay & LED sesuai skematik
  - [ ] Durasi irigasi diatur
- [ ] Code di-upload ke ESP32
- [ ] Serial Monitor menunjukkan status "WiFi Connected"
- [ ] Dashboard web menampilkan panel irigasi
- [ ] Bisa kontrol pompa dari dashboard

---

## 📞 Support & Next Steps

### Untuk Integrasi Lebih Lanjut:
1. **Mobile App Companion** - Ubah frontend menjadi React Native/Flutter
2. **Cloud Hosting** - Deploy Flask ke cloud (Heroku, AWS)
3. **Advanced AI** - Gunakan sensor data untuk automatic watering
4. **Multi-Device** - Kelola beberapa pemompa sekaligus
5. **Data Logging** - Arsipkan ke cloud untuk analisis trend

### File Reference:
- **Database:** `schema.sql` dan `database/schema.sql`
- **Backend:** `routes/api.py`, `routes/web.py`
- **Firmware:** `esp32_example_updated.ino`
- **Frontend:** `templates/irrigation_panel.html`
- **Models:** `models/irrigation.py`

---

**Sistem ini siap digunakan! Semoga berhasil dengan smart agriculture system Anda.** 🌱💧
