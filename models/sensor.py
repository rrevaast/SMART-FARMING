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
            (temperature, humidity, soil_moisture, light, water_level, device_id)
        VALUES (%s, %s, %s, %s, %s, %s)
    """
    return execute_query(query, (
        data['temperature'],
        data['humidity'],
        data['soil_moisture'],
        data['light'],
        data['water_level'],
        data.get('device_id', 'ESP32-001')
    ))


def get_latest_sensor_data() -> dict:
    """Ambil satu data sensor terbaru."""
    query = "SELECT * FROM sensor_data ORDER BY created_at DESC LIMIT 1"
    return execute_query(query, fetch_one=True)


def get_sensor_history(hours: int = 24, limit: int = 100) -> list:
    """
    Ambil riwayat data sensor dalam N jam terakhir.
    Maksimum `limit` baris untuk efisiensi grafik.
    """
    query = """
        SELECT * FROM sensor_data
        WHERE created_at >= NOW() - INTERVAL %s HOUR
        ORDER BY created_at ASC
        LIMIT %s
    """
    return execute_query(query, (hours, limit), fetch=True)


def get_sensor_stats_today() -> dict:
    """Statistik rata-rata hari ini."""
    query = """
        SELECT
            ROUND(AVG(temperature),    2) AS avg_temperature,
            ROUND(AVG(humidity),       2) AS avg_humidity,
            ROUND(AVG(soil_moisture),  2) AS avg_soil_moisture,
            ROUND(AVG(light),          2) AS avg_light,
            ROUND(AVG(water_level),    2) AS avg_water_level,
            COUNT(*) AS data_points
        FROM sensor_data
        WHERE DATE(created_at) = CURDATE()
    """
    return execute_query(query, fetch_one=True)
