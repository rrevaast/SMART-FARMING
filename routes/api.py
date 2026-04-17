from flask import Blueprint, request, jsonify, current_app
from models.sensor import save_sensor_data, get_sensor_history, get_sensor_stats_today
from models.alerts import save_alert, get_recent_alerts
from models.recommendations import save_recommendation, get_recent_recommendations
from ai_engine.rules import analyze_sensor_data
from notifications.whatsapp import send_whatsapp_alert
from config import Config
import time

api_bp = Blueprint('api', __name__)

# Track last alert time to prevent spam
last_alert_time = 0

@api_bp.route('/sensor-data', methods=['POST'])
def receive_sensor_data():
    """
    Endpoint untuk menerima data dari ESP32.
    Format JSON yang diharapkan:
    {
        "temperature": 28,
        "humidity": 65,
        "soil_moisture": 42,
        "light": 12000,
        "water_level": 78
    }
    """
    data = request.json
    if not data:
        return jsonify({"error": "No data provided"}), 400

    required_fields = ['temperature', 'humidity', 'soil_moisture', 'light', 'water_level']
    if not all(field in data for field in required_fields):
        return jsonify({"error": "Missing required sensor fields"}), 400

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
    check_alerts_and_notify(data, ai_result)

    return jsonify({
        "status": "success",
        "message": "Data saved successfully",
        "sensor_id": sensor_id,
        "ai_analysis": ai_result
    }), 201


def check_alerts_and_notify(data: dict, ai_result: dict):
    global last_alert_time
    
    thresholds = Config.ALERT_THRESHOLDS
    critical_messages = []

    if data['soil_moisture'] < thresholds['soil_moisture_low']:
        msg = f"Tanah terlalu kering ({data['soil_moisture']}%)"
        critical_messages.append(msg)
        save_alert('critical_soil', msg, data['soil_moisture'])

    if data['temperature'] > thresholds['temperature_high']:
        msg = f"Suhu terlalu panas ({data['temperature']}°C)"
        critical_messages.append(msg)
        save_alert('critical_temp', msg, data['temperature'])

    if data['water_level'] < thresholds['water_level_low']:
        msg = f"Level air tangki sangat rendah ({data['water_level']}%)"
        critical_messages.append(msg)
        save_alert('critical_water', msg, data['water_level'])
        
    if data['humidity'] < thresholds['humidity_low']:
        msg = f"Kelembaban udara sangat rendah ({data['humidity']}%)"
        critical_messages.append(msg)
        save_alert('critical_humidity', msg, data['humidity'])

    if critical_messages:
        current_time = time.time()
        if (current_time - last_alert_time) > Config.WA_COOLDOWN_SECONDS:
            alert_text = "*Smart Agriculture Alert*\n\n"
            for m in critical_messages:
                alert_text += f"⚠️ {m}\n"
            
            alert_text += f"\n*Status:* {ai_result['health_status']}\n"
            alert_text += f"*Rekomendasi:*\n{ai_result['recommendation_text']}"
            
            success = send_whatsapp_alert(alert_text)
            if success:
                last_alert_time = current_time

@api_bp.route('/history', methods=['GET'])
def get_history():
    history = get_sensor_history(hours=24, limit=100)
    return jsonify(history)

@api_bp.route('/stats/today', methods=['GET'])
def get_today_stats():
    stats = get_sensor_stats_today()
    return jsonify(stats)

@api_bp.route('/alerts/recent', methods=['GET'])
def get_alerts():
    alerts = get_recent_alerts(limit=5)
    return jsonify(alerts)


# ============================================================
# IRRIGATION CONTROL ENDPOINTS
# ============================================================

from models.irrigation import (
    save_irrigation_log, get_current_irrigation_status,
    save_irrigation_schedule, get_current_schedule,
    get_irrigation_history, get_today_irrigation_stats
)

@api_bp.route('/irrigation/on', methods=['POST'])
def irrigation_on():
    """
    Endpoint untuk manual ON dari Web Dashboard atau ESP32.
    """
    from models.irrigation import save_irrigation_log
    
    save_irrigation_log(relay_status=True, trigger_type='manual_on')
    
    socketio = current_app.extensions.get('socketio')
    if socketio:
        socketio.emit('irrigation_status_update', {
            'relay_status': True,
            'trigger_type': 'manual_on',
            'timestamp': time.strftime('%Y-%m-%d %H:%M:%S')
        })
    
    return jsonify({"status": "success", "message": "Pompa irigasi dinyalakan"}), 200


@api_bp.route('/irrigation/off', methods=['POST'])
def irrigation_off():
    """
    Endpoint untuk manual OFF dari Web Dashboard atau ESP32.
    """
    from models.irrigation import save_irrigation_log
    
    save_irrigation_log(relay_status=False, trigger_type='manual_off')
    
    socketio = current_app.extensions.get('socketio')
    if socketio:
        socketio.emit('irrigation_status_update', {
            'relay_status': False,
            'trigger_type': 'manual_off',
            'timestamp': time.strftime('%Y-%m-%d %H:%M:%S')
        })
    
    return jsonify({"status": "success", "message": "Pompa irigasi dimatikan"}), 200


@api_bp.route('/irrigation/status', methods=['GET'])
def get_irrigation_status():
    """
    Endpoint untuk ESP32 mengambil status irigasi terkini.
    Juga menampilkan jadwal yang aktif.
    """
    status = get_current_irrigation_status()
    schedule = get_current_schedule()
    
    return jsonify({
        "relay_status": status[1] if status else False,
        "trigger_type": status[2] if status else None,
        "last_update": status[5].isoformat() if status and status[5] else None,
        "schedule_hour": schedule[0] if schedule else 0,
        "schedule_minute": schedule[1] if schedule else 0,
        "schedule_active": schedule[2] if schedule else False
    }), 200


@api_bp.route('/irrigation/schedule', methods=['POST'])
def set_irrigation_schedule():
    """
    Endpoint untuk mengatur jadwal irigasi.
    Body: {"hour": 7, "minute": 30, "is_active": true}
    """
    data = request.json
    if not data or 'hour' not in data or 'minute' not in data:
        return jsonify({"error": "Missing hour or minute"}), 400
    
    hour = int(data['hour'])
    minute = int(data['minute'])
    is_active = data.get('is_active', True)
    
    if hour < 0 or hour > 23 or minute < 0 or minute > 59:
        return jsonify({"error": "Invalid hour or minute"}), 400
    
    save_irrigation_schedule(hour, minute, is_active)
    
    socketio = current_app.extensions.get('socketio')
    if socketio:
        socketio.emit('schedule_updated', {
            'hour': hour,
            'minute': minute,
            'is_active': is_active
        })
    
    return jsonify({
        "status": "success",
        "message": f"Jadwal irigasi diatur untuk {hour:02d}:{minute:02d}",
        "schedule": {
            "hour": hour,
            "minute": minute,
            "is_active": is_active
        }
    }), 200


@api_bp.route('/irrigation/log', methods=['POST'])
def log_irrigation_action():
    """
    Endpoint untuk ESP32 melaporkan aksi irigasi.
    Body: {
        "relay_status": true,
        "trigger_type": "schedule",
        "duration": 90
    }
    """
    data = request.json
    if not data or 'relay_status' not in data or 'trigger_type' not in data:
        return jsonify({"error": "Missing required fields"}), 400
    
    relay_status = bool(data['relay_status'])
    trigger_type = data['trigger_type']
    duration = data.get('duration', None)
    
    save_irrigation_log(relay_status, trigger_type, duration)
    
    socketio = current_app.extensions.get('socketio')
    if socketio:
        socketio.emit('irrigation_log_update', {
            'relay_status': relay_status,
            'trigger_type': trigger_type,
            'duration': duration,
            'timestamp': time.strftime('%Y-%m-%d %H:%M:%S')
        })
    
    return jsonify({"status": "success", "message": "Log irigasi tersimpan"}), 201


@api_bp.route('/irrigation/history', methods=['GET'])
def get_irrigation_log():
    """
    Endpoint untuk mengambil history irigasi.
    Query param: ?limit=50
    """
    limit = request.args.get('limit', 50, type=int)
    history = get_irrigation_history(limit)
    
    return jsonify([{
        'id': h[0],
        'relay_status': h[1],
        'trigger_type': h[2],
        'duration': h[3],
        'scheduled_time': h[4].isoformat() if h[4] else None,
        'created_at': h[5].isoformat()
    } for h in history]), 200


@api_bp.route('/irrigation/stats/today', methods=['GET'])
def get_irrigation_today_stats():
    """
    Endpoint untuk mengambil statistik irigasi hari ini.
    """
    stats = get_today_irrigation_stats()
    
    return jsonify({
        "total_trigger": stats[0],
        "total_on": stats[1],
        "total_off": stats[2],
        "total_duration_seconds": stats[3] or 0
    }), 200
