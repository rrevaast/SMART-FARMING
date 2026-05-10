from flask import Blueprint, request, jsonify, current_app
from models.sensor import save_sensor_data, get_sensor_history, get_sensor_stats_today, get_latest_sensor_data
from models.alerts import save_alert, get_recent_alerts, get_active_alerts, resolve_alerts_by_type, resolve_all_old_duplicates
from models.recommendations import save_recommendation, get_recent_recommendations
from ai_engine.rules import analyze_sensor_data
from notifications.whatsapp import send_whatsapp_alert
from config import Config
import time

# Bersihkan duplikat alert lama saat server (re)start
try:
    resolve_all_old_duplicates()
except Exception:
    pass  # Abaikan jika DB belum siap

api_bp = Blueprint('api', __name__)

# Track last alert time to prevent spam
last_alert_time = 0

@api_bp.route('/sensor-data', methods=['POST'])
def receive_sensor_data():
    """
    Endpoint untuk menerima data dari ESP32.
    {
        "soil_moisture": 42,
        "water_level": 78,
        "distance": 15.5,
        "water_raw": 1900,
        "soil_raw": 2500
    }
    """
    data = request.json
    if not data:
        return jsonify({"error": "No data provided"}), 400

    required_fields = ['soil_moisture', 'water_level']
    if not all(field in data for field in required_fields):
        return jsonify({"error": "Missing required sensor fields"}), 400

    # Handle backward compatibility
    if 'distance' not in data: data['distance'] = 0
    if 'water_raw' not in data: data['water_raw'] = 0
    if 'soil_raw' not in data: data['soil_raw'] = 0
    if 'soil_valid' not in data: data['soil_valid'] = 1           # default: valid
    if 'water_analog_valid' not in data: data['water_analog_valid'] = 1

    # ============================================================
    # VALIDASI SENSOR — deteksi bacaan tidak valid / sensor belum terpasang
    # ============================================================
    dist          = float(data.get('distance', 0))
    water_raw_val = int(data.get('water_raw', 0))
    water_level   = int(data.get('water_level', 0))
    soil_raw_val  = int(data.get('soil_raw', 0))

    # Ultrasonik valid jika ada echo nyata (> 1 cm)
    distance_valid = dist > 1.0

    # Cross-check: jika ultrasonik bilang "100% penuh" TAPI sensor analog
    # menunjukkan TIDAK ada air (water_raw < 50) → sensor ultrasonik
    # sedang membaca objek acak di udara (meja/lantai/langit-langit),
    # BUKAN permukaan air → bacaan TIDAK VALID
    cross_check_fail = (water_level >= 98 and water_raw_val < 50)

    # Soil sensor: ESP32 mengirim -1 jika belum terpasang (ADC >= 4000 atau <= 100)
    soil_valid = int(data.get('soil_valid', 1)) == 1
    if not soil_valid or soil_raw_val >= 4000 or soil_raw_val <= 100:
        soil_valid = False
    # Normalisasi soil_moisture untuk DB (tidak boleh negatif)
    if int(data.get('soil_moisture', 0)) < 0:
        data['soil_moisture'] = 0

    data['_distance_valid']        = distance_valid
    data['_water_raw_valid']       = (water_raw_val > 50)
    data['_water_level_uncertain'] = (not distance_valid) or cross_check_fail
    data['_soil_valid']            = soil_valid

    # 1. Simpan data ke Database
    sensor_id = save_sensor_data(data)

    # 2. Jalankan AI Recommendation
    ai_result = analyze_sensor_data(data)
    save_recommendation(ai_result['health_status'], ai_result['recommendation_text'])

    # 3. Emit ke Socket.IO (ke Dashboard)
    socketio = current_app.extensions.get('socketio')
    if socketio:
        socket_data = {
            "sensor": data,
            "ai": ai_result
        }
        socketio.emit('new_sensor_data', socket_data)

    # 4. Pengecekan Kondisi Kritis (Alert) dan Kirim WhatsApp
    check_alerts_and_notify(data, ai_result, sensor_id)

    return jsonify({
        "status": "success",
        "message": "Data saved successfully",
        "sensor_id": sensor_id,
        "ai_analysis": ai_result
    }), 201


def check_alerts_and_notify(data: dict, ai_result: dict, sensor_id: int):
    global last_alert_time
    
    alerts = ai_result.get('alerts', [])
    alert_types_now = {a['type'] for a in alerts}

    sm = data.get('soil_moisture', 0)
    wl = data.get('water_level', 0)

    # ---- AUTO-RESOLVE ----
    # Kelembaban tanah: resolve jika kembali normal
    if sm >= Config.ALERT_THRESHOLDS['soil_moisture_low']:
        resolve_alerts_by_type('critical_soil')

    # Level air tangki: HANYA resolve jika sensor ultrasonik VALID
    # (distance > 1 cm berarti sensor sudah terpasang dan membaca objek nyata)
    if not data.get('_water_level_uncertain', False):
        if wl >= Config.ALERT_THRESHOLDS['water_level_low']:
            resolve_alerts_by_type('critical_water')
    # Jika sensor tidak valid, JANGAN resolve → biarkan alert tetap ada

    # 2. Simpan peringatan BARU ke tabel alerts
    for alt in alerts:
        save_alert(alt['type'], alt['msg'], alt['val'], sensor_id)

    # 3. Emit alert update ke semua client Socket.IO
    socketio = current_app.extensions.get('socketio')
    if socketio:
        active = get_active_alerts()

        # Sertakan data sensor terkini agar badge di halaman peringatan update real-time
        uncertain = data.get('_water_level_uncertain', False)
        socketio.emit('alerts_updated', {
            'active_count': len(active),
            'alerts': [
                {
                    'id':           a['id'],
                    'alert_type':   a['alert_type'],
                    'message':      a['message'],
                    'sensor_value': float(a['sensor_value']),
                    'created_at':   str(a['created_at'])
                } for a in active
            ],
            'latest_sensor': {
                'soil_moisture':   data.get('soil_moisture'),
                'water_level':     data.get('water_level') if not uncertain else None,
                'distance':        data.get('distance', 0),
                'water_raw':       data.get('water_raw', 0),
                'distance_valid':  data.get('_distance_valid', False),
                'water_raw_valid': data.get('_water_raw_valid', False),
            }
        })

    # 4. Kirim notifikasi WA bila ada alert BARU
    if alerts:
        current_time = time.time()
        if (current_time - last_alert_time) > Config.WA_COOLDOWN_SECONDS:
            alert_text = "*Peringatan Smart Tembikar*\n\n"
            for alt in alerts:
                alert_text += f"⚠️ {alt['msg']}\n"
            
            import json
            recs = json.loads(ai_result['recommendation_text'])
            rec_str = "\n".join([f"- {r}" for r in recs])
            
            alert_text += f"\n*Status:* {ai_result['health_status']}\n"
            alert_text += f"*Rekomendasi AI:*\n{rec_str}"
            
            success = send_whatsapp_alert(alert_text)
            if success:
                last_alert_time = current_time

@api_bp.route('/latest', methods=['GET'])
def get_latest():
    """
    Endpoint: data sensor terbaru + AI analysis.
    Digunakan oleh dashboard saat pertama load DAN polling fallback.
    Response format SAMA dengan Socket.IO event 'new_sensor_data':
      { "sensor": {...}, "ai": {...} }
    """
    from models.sensor import get_latest_sensor_data
    data = get_latest_sensor_data()
    if not data:
        return jsonify({}), 204  # No Content — belum ada data dari ESP32

    # Konversi Row → dict, datetime → string
    sensor_dict = {}
    for key, val in dict(data).items():
        if hasattr(val, 'isoformat'):
            sensor_dict[key] = val.isoformat()
        else:
            sensor_dict[key] = val

    # Jalankan AI analysis agar dashboard polling mendapat data yang SAMA
    # persis seperti yang dikirim via Socket.IO
    ai_result = analyze_sensor_data(sensor_dict)

    return jsonify({
        "sensor": sensor_dict,
        "ai": ai_result
    })

@api_bp.route('/history', methods=['GET'])
def get_history():
    timeframe = request.args.get('timeframe', 'daily')
    hours = 24
    limit = 500
    if timeframe == 'hourly':
        hours = 1
        limit = 60
    elif timeframe == 'weekly':
        hours = 168
        limit = 1000

    history = get_sensor_history(hours=hours, limit=limit)
    # Konversi datetime objects ke string
    safe_history = []
    for row in (history or []):
        safe_row = {}
        for key, val in dict(row).items():
            if hasattr(val, 'isoformat'):
                safe_row[key] = val.isoformat()
            else:
                safe_row[key] = val
        safe_history.append(safe_row)
    return jsonify(safe_history)


@api_bp.route('/stats/today', methods=['GET'])
def get_today_stats():
    stats = get_sensor_stats_today()
    return jsonify(stats)

@api_bp.route('/alerts/recent', methods=['GET'])
def get_alerts():
    alerts = get_recent_alerts(limit=5)
    return jsonify(alerts)

@api_bp.route('/alerts/active', methods=['GET'])
def get_alerts_active():
    """Endpoint: ambil semua alert aktif + status validitas sensor."""
    active  = get_active_alerts()
    latest  = get_latest_sensor_data()

    # Tentukan validitas sensor dari data terbaru
    dist          = float(latest['distance']) if latest and latest.get('distance') is not None else 0
    water_raw_val = int(latest['water_raw'])  if latest and latest.get('water_raw')  is not None else 0
    soil_moisture = latest['soil_moisture']   if latest else None
    water_level   = latest['water_level']     if latest else None

    distance_valid   = dist > 1.0
    water_raw_valid  = water_raw_val > 50

    return jsonify({
        'active_count': len(active),
        'alerts': [
            {
                'id':           a['id'],
                'alert_type':   a['alert_type'],
                'message':      a['message'],
                'sensor_value': float(a['sensor_value']),
                'created_at':   str(a['created_at'])
            } for a in active
        ],
        'latest_sensor': {
            'soil_moisture':    soil_moisture,
            # Tampilkan water_level HANYA jika sensor valid
            # (distance > 1cm DAN tidak cross-check fail: water_level=100 tapi water_raw=0)
            'water_level':      water_level if (distance_valid and not (water_level is not None and int(water_level) >= 98 and water_raw_val < 50)) else None,
            'distance':         dist,
            'water_raw':        water_raw_val,
            'distance_valid':   distance_valid,
            'water_raw_valid':  water_raw_valid,
        }
    })

@api_bp.route('/alerts/cleanup', methods=['POST'])
def cleanup_alerts():
    """Bersihkan duplikat alert lama — hanya sisakan 1 alert aktif per tipe."""
    try:
        resolve_all_old_duplicates()
        active = get_active_alerts()
        return jsonify({'status': 'ok', 'remaining_active': len(active)})
    except Exception as e:
        return jsonify({'status': 'error', 'message': str(e)}), 500
