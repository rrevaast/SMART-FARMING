# ============================================================
# models/sensor.py - Model untuk tabel sensor_data
# ============================================================

from models.db import execute_query


def save_sensor_data(data: dict) -> int:
    """
    Simpan satu baris data sensor ke DB.
    
    Returns:
        ID baris yang baru disimpan
    """
    query = """
        INSERT INTO sensor_data
            (soil_moisture, water_level, distance, water_raw, soil_raw, device_id)
        VALUES (%s, %s, %s, %s, %s, %s)
    """
    return execute_query(query, (
        data['soil_moisture'],
        data['water_level'],
        data.get('distance', 0),
        data.get('water_raw', 0),
        data.get('soil_raw', 0),
        data.get('device_id', 'ESP32-001')
    ))


def get_latest_sensor_data() -> dict:
    """Ambil satu data sensor terbaru."""
    query = "SELECT * FROM sensor_data ORDER BY created_at DESC LIMIT 1"
    return execute_query(query, fetch_one=True)


def get_sensor_history(hours: int = 24, limit: int = 500) -> list:
    """
    Ambil riwayat data sensor dalam N jam terakhir.
    Mengambil record terbaru lalu di-reverse agar urutan waktu ascending.
    """
    query = """
        SELECT * FROM (
            SELECT * FROM sensor_data
            WHERE created_at >= NOW() - INTERVAL %s HOUR
            ORDER BY created_at DESC
            LIMIT %s
        ) AS sub
        ORDER BY created_at ASC
    """
    return execute_query(query, (hours, limit), fetch=True)


def get_sensor_stats_today() -> dict:
    """Statistik rata-rata hari ini."""
    query = """
        SELECT
            ROUND(AVG(soil_moisture),  2) AS avg_soil_moisture,
            ROUND(AVG(water_level),    2) AS avg_water_level,
            COUNT(*) AS data_points
        FROM sensor_data
        WHERE DATE(created_at) = CURDATE()
    """
    return execute_query(query, fetch_one=True)
