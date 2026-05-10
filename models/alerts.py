from models.db import execute_query
from datetime import datetime

def save_alert(alert_type: str, message: str, sensor_value: float, sensor_data_id: int = None) -> int:
    """Simpan peringatan (alert) ke DB — hanya jika belum ada alert aktif dengan tipe sama."""
    # CEK DUPLIKAT: jika sudah ada alert aktif dengan tipe ini, skip
    if alert_exists_active(alert_type):
        return None  # Sudah ada, tidak perlu buat baru
    query = """
        INSERT INTO alerts (alert_type, message, sensor_value, sensor_data_id)
        VALUES (%s, %s, %s, %s)
    """
    return execute_query(query, (alert_type, message, sensor_value, sensor_data_id))

def alert_exists_active(alert_type: str) -> bool:
    """Cek apakah sudah ada alert aktif (belum resolved) dengan tipe tertentu."""
    query = """
        SELECT COUNT(*) AS cnt FROM alerts
        WHERE alert_type = %s AND is_resolved = FALSE
    """
    result = execute_query(query, (alert_type,), fetch_one=True)
    return result and result['cnt'] > 0

def get_recent_alerts(limit: int = 10) -> list:
    """Ambil daftar alerts terbaru (aktif maupun sudah selesai)."""
    query = """
        SELECT * FROM alerts
        ORDER BY created_at DESC
        LIMIT %s
    """
    return execute_query(query, (limit,), fetch=True)

def get_active_alerts() -> list:
    """Ambil hanya alerts yang BELUM diselesaikan."""
    query = """
        SELECT * FROM alerts
        WHERE is_resolved = FALSE
        ORDER BY created_at DESC
    """
    return execute_query(query, fetch=True)

def resolve_alert(alert_id: int):
    """Menandai satu alert sebagai 'resolved'."""
    query = """
        UPDATE alerts
        SET is_resolved = TRUE, resolved_at = %s
        WHERE id = %s
    """
    execute_query(query, (datetime.now(), alert_id))

def resolve_alerts_by_type(alert_type: str):
    """
    Selesaikan semua alert aktif dengan tipe tertentu.
    Dipanggil otomatis saat sensor kembali ke kondisi normal.
    """
    query = """
        UPDATE alerts
        SET is_resolved = TRUE, resolved_at = %s
        WHERE alert_type = %s AND is_resolved = FALSE
    """
    execute_query(query, (datetime.now(), alert_type))

def resolve_all_old_duplicates():
    """
    Bersihkan duplikat lama: untuk setiap tipe alert aktif,
    hanya sisakan 1 yang terbaru, resolve sisanya.
    """
    query = """
        UPDATE alerts a
        JOIN (
            SELECT alert_type, MAX(id) AS latest_id
            FROM alerts
            WHERE is_resolved = FALSE
            GROUP BY alert_type
        ) latest ON a.alert_type = latest.alert_type
        SET a.is_resolved = TRUE, a.resolved_at = %s
        WHERE a.is_resolved = FALSE AND a.id != latest.latest_id
    """
    execute_query(query, (datetime.now(),))
