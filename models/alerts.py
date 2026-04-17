from models.db import execute_query

def save_alert(alert_type: str, message: str, sensor_value: float) -> int:
    """Simpan peringatan (alert) ke DB."""
    query = """
        INSERT INTO alerts (sensor_data_id, alert_type, alert_level, message)
        VALUES (
            (SELECT id FROM sensor_data ORDER BY created_at DESC LIMIT 1),
            %s, 'BAHAYA', %s
        )
    """
    return execute_query(query, (alert_type, message))

def get_recent_alerts(limit: int = 10) -> list:
    """Ambil daftar alerts terbaru."""
    query = """
        SELECT * FROM alerts
        ORDER BY created_at DESC
        LIMIT %s
    """
    return execute_query(query, (limit,), fetch=True)

def resolve_alert(alert_id: int):
    """Menandai alert sebagai 'resolved'."""
    query = """
        UPDATE alerts
        SET is_sent_wa = TRUE
        WHERE id = %s
    """
    execute_query(query, (alert_id,))
