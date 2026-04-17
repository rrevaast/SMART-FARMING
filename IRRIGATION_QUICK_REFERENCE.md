# 🚰 Irrigation System - Quick Reference

## ESP32 Configuration
```cpp
// WiFi
const char* ssid = "Multo";
const char* password = "12345678";

// Backend - UBAH DENGAN IP PC ANDA
const char* backendServer = "http://192.168.1.100:5000";

// Pin Konfigurasi
#define RELAY_PIN 26              // GPIO26 untuk relay pompa
#define WIFI_LED 2                // GPIO2 untuk LED status
const long waterDuration = 90000;  // 90 detik
```

---

## API Endpoints Cepat

### 1️⃣ Control Pump
```bash
# ON
curl -X POST http://localhost:5000/api/irrigation/on

# OFF
curl -X POST http://localhost:5000/api/irrigation/off
```

### 2️⃣ Get Status
```bash
curl http://localhost:5000/api/irrigation/status
```

**Response:**
```json
{
  "relay_status": false,
  "schedule_hour": 7,
  "schedule_minute": 30,
  "schedule_active": true
}
```

### 3️⃣ Set Schedule
```bash
curl -X POST http://localhost:5000/api/irrigation/schedule \
  -H "Content-Type: application/json" \
  -d '{"hour": 7, "minute": 30}'
```

### 4️⃣ Get History
```bash
curl http://localhost:5000/api/irrigation/history?limit=10
```

### 5️⃣ Get Stats
```bash
curl http://localhost:5000/api/irrigation/stats/today
```

---

## Database Commands

### Check Schedules
```sql
SELECT * FROM irrigation_schedules;
```

### Check Recent Logs
```sql
SELECT * FROM irrigation_logs ORDER BY created_at DESC LIMIT 5;
```

### Today Stats
```sql
SELECT 
  COUNT(*) as total,
  SUM(relay_status) as on_count,
  SUM(duration) as total_duration
FROM irrigation_logs
WHERE DATE(created_at) = CURDATE();
```

---

## Common Issues & Fixes

| Issue | Fix |
|-------|-----|
| ESP32 can't connect to backend | Check IP: `ipconfig` and update `backendServer` |
| Pump not turning on at schedule | Check Serial Monitor, verify NTP sync |
| Dashboard doesn't show irrigation | Include `irrigation_panel.html` in dashboard |
| API returns 400 error | Check JSON format and Content-Type header |
| Relay not triggering | Check GPIO pin, relay wiring, relay power |

---

## Frontend Integration

### Add to Dashboard
In `templates/dashboard.html`, add before `{% endblock %}`:
```html
{% include "irrigation_panel.html" %}
```

### JavaScript Functions Available
```javascript
controlIrrigation('on')      // Turn pump on
controlIrrigation('off')     // Turn pump off
saveSchedule()               // Save schedule from inputs
updateIrrigationStatus()     // Refresh status
updateIrrigationStats()      // Refresh statistics
updateIrrigationHistory()    // Refresh history
```

---

## Test Checklist

- [ ] ESP32 shows "WiFi Connected" in Serial
- [ ] Backend endpoint `/api/irrigation/status` returns data
- [ ] Dashboard shows irrigation panel without errors (F12)
- [ ] Can manually control pump from dashboard
- [ ] Pump turns on at scheduled time
- [ ] History logs appear in database
- [ ] Statistics calculate correctly

---

## Useful MySQL Queries

**Insert initial schedule:**
```sql
INSERT INTO irrigation_schedules (schedule_hour, schedule_minute, is_active) 
VALUES (7, 30, TRUE);
```

**Clear today's logs:**
```sql
DELETE FROM irrigation_logs WHERE DATE(created_at) = CURDATE();
```

**Disable auto schedule:**
```sql
UPDATE irrigation_schedules SET is_active = FALSE;
```

**View trigger counts per hour:**
```sql
SELECT 
  HOUR(created_at) as hour,
  COUNT(*) as triggers
FROM irrigation_logs
WHERE DATE(created_at) = CURDATE()
GROUP BY HOUR(created_at)
ORDER BY hour;
```

---

## Dashboard URLs

| Page | URL |
|------|-----|
| Main Dashboard | http://localhost:5000/ |
| API Status | http://localhost:5000/api/irrigation/status |
| ESP32 Local | http://192.168.1.102/ |

---

**Need help? Check IRRIGATION_INTEGRATION_GUIDE.md for detailed setup** 📖
