from models.db import execute_query

def save_daily_report(date_str: str, avg_temp: float, avg_hum: float, avg_soil: float, avg_light: float, avg_water: float, data_points: int):
    """Simpan laporan harian."""
    query = """
        INSERT INTO daily_reports 
        (report_date, avg_temperature, avg_humidity, avg_soil_moisture, avg_light, avg_water_level, total_data_points)
        VALUES (%s, %s, %s, %s, %s, %s, %s)
        ON DUPLICATE KEY UPDATE
            avg_temperature = VALUES(avg_temperature),
            avg_humidity = VALUES(avg_humidity),
            avg_soil_moisture = VALUES(avg_soil_moisture),
            avg_light = VALUES(avg_light),
            avg_water_level = VALUES(avg_water_level),
            total_data_points = VALUES(total_data_points)
    """
    execute_query(query, (date_str, avg_temp, avg_hum, avg_soil, avg_light, avg_water, data_points))


def get_daily_reports(limit: int = 7) -> list:
    """Ambil data laporan harian beberapa hari terakhir."""
    query = """
        SELECT * FROM daily_reports
        ORDER BY report_date DESC
        LIMIT %s
    """
    return execute_query(query, (limit,), fetch=True)


def get_weekly_reports(limit: int = 4) -> list:
    """Ambil data laporan mingguan."""
    query = """
        SELECT * FROM weekly_reports
        ORDER BY start_date DESC
        LIMIT %s
    """
    return execute_query(query, (limit,), fetch=True)


def get_monthly_reports(limit: int = 6) -> list:
    """Ambil data laporan bulanan."""
    query = """
        SELECT * FROM monthly_reports
        ORDER BY report_month DESC
        LIMIT %s
    """
    return execute_query(query, (limit,), fetch=True)
