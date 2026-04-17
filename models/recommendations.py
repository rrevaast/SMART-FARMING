from models.db import execute_query

def save_recommendation(health_status: str, recommendation_text: str) -> int:
    """Simpan rekomendasi AI ke database."""
    query = """
        INSERT INTO recommendations (sensor_data_id, plant_status, recommendations)
        VALUES (
            (SELECT id FROM sensor_data ORDER BY created_at DESC LIMIT 1),
            %s, %s
        )
    """
    return execute_query(query, (health_status, recommendation_text))

def get_latest_recommendation() -> dict:
    """Ambil rekomendasi terbaru."""
    query = """
        SELECT * FROM recommendations
        ORDER BY created_at DESC
        LIMIT 1
    """
    return execute_query(query, fetch_one=True)

def get_recent_recommendations(limit: int = 5) -> list:
    """Ambil beberapa rekomendasi terbaru."""
    query = """
        SELECT * FROM recommendations
        ORDER BY created_at DESC
        LIMIT %s
    """
    return execute_query(query, (limit,), fetch=True)
