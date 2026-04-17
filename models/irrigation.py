# ============================================================
# models/irrigation.py - Model untuk Sistem Irigasi Smart
# ============================================================

from models.db import execute_query, get_connection
from datetime import datetime
import mysql.connector


def save_irrigation_log(relay_status, trigger_type, duration=None, scheduled_time=None):
    """
    Simpan log irigasi ke database.
    trigger_type: 'manual_on', 'manual_off', 'schedule', 'auto_stop'
    """
    try:
        query = """
            INSERT INTO irrigation_logs 
            (relay_status, trigger_type, duration, scheduled_time, created_at)
            VALUES (%s, %s, %s, %s, NOW())
        """
        params = (relay_status, trigger_type, duration, scheduled_time)
        result = execute_query(query, params)
        return result
    except Exception as e:
        print(f"[IRRIGATION ERROR] Gagal menyimpan log: {e}")
        return None


def get_current_irrigation_status():
    """Ambil status irigasi terkini."""
    try:
        query = """
            SELECT id, relay_status, trigger_type, duration, scheduled_time, created_at
            FROM irrigation_logs
            ORDER BY created_at DESC
            LIMIT 1
        """
        result = execute_query(query, fetch_one=True)
        return result if result else None
    except Exception as e:
        print(f"[IRRIGATION ERROR] Gagal mengambil status: {e}")
        return None


def save_irrigation_schedule(hour, minute, is_active=True):
    """Simpan jadwal irigasi."""
    try:
        query = """
            INSERT INTO irrigation_schedules 
            (schedule_hour, schedule_minute, is_active, created_at)
            VALUES (%s, %s, %s, NOW())
            ON DUPLICATE KEY UPDATE
            schedule_hour=%s, schedule_minute=%s, is_active=%s
        """
        params = (hour, minute, is_active, hour, minute, is_active)
        execute_query(query, params)
        return True
    except Exception as e:
        print(f"[IRRIGATION ERROR] Gagal menyimpan jadwal: {e}")
        return False


def get_current_schedule():
    """Ambil jadwal irigasi yang aktif."""
    try:
        query = """
            SELECT schedule_hour, schedule_minute, is_active
            FROM irrigation_schedules
            WHERE is_active = TRUE
            ORDER BY created_at DESC
            LIMIT 1
        """
        result = execute_query(query, fetch_one=True)
        return result if result else None
    except Exception as e:
        print(f"[IRRIGATION ERROR] Gagal mengambil jadwal: {e}")
        return None


def get_irrigation_history(limit=50):
    """Ambil history irigasi."""
    try:
        query = """
            SELECT id, relay_status, trigger_type, duration, scheduled_time, created_at
            FROM irrigation_logs
            ORDER BY created_at DESC
            LIMIT %s
        """
        result = execute_query(query, (limit,), fetch=True)
        return result if result else []
    except Exception as e:
        print(f"[IRRIGATION ERROR] Gagal mengambil history: {e}")
        return []


def get_today_irrigation_stats():
    """Ambil statistik irigasi hari ini."""
    try:
        query = """
            SELECT 
                COUNT(*) as total_trigger,
                SUM(CASE WHEN relay_status = 1 THEN 1 ELSE 0 END) as total_on,
                SUM(CASE WHEN relay_status = 0 THEN 1 ELSE 0 END) as total_off,
                SUM(duration) as total_duration
            FROM irrigation_logs
            WHERE DATE(created_at) = CURDATE()
        """
        result = execute_query(query, fetch_one=True)
        return result if result else {
            'total_trigger': 0,
            'total_on': 0,
            'total_off': 0,
            'total_duration': 0
        }
    except Exception as e:
        print(f"[IRRIGATION ERROR] Gagal mengambil stats: {e}")
        return None
