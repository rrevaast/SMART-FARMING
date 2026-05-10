# ============================================================
# models/leaf_photos.py - Leaf photos database queries
# ============================================================

from models.db import execute_query

def init_leaf_photos_table():
    """Memastikan tabel leaf_photos ada dan kolom photo_time tersedia."""
    # Buat tabel jika belum ada (dengan kolom photo_time)
    query = """
    CREATE TABLE IF NOT EXISTS leaf_photos (
        id INT AUTO_INCREMENT PRIMARY KEY,
        photo_date DATE NOT NULL,
        photo_time TIME DEFAULT NULL,
        description TEXT,
        photo_path VARCHAR(255) NOT NULL,
        created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
    )
    """
    execute_query(query)

    # Tambahkan kolom photo_time jika tabel sudah ada tapi belum punya kolom ini
    try:
        execute_query("ALTER TABLE leaf_photos ADD COLUMN photo_time TIME DEFAULT NULL AFTER photo_date")
    except Exception:
        pass  # Kolom sudah ada, abaikan error

def save_leaf_photo(photo_date, photo_time, description, photo_path):
    """Menyimpan data foto daun ke database (dengan waktu)."""
    query = """
    INSERT INTO leaf_photos (photo_date, photo_time, description, photo_path)
    VALUES (%s, %s, %s, %s)
    """
    return execute_query(query, (photo_date, photo_time or None, description, photo_path))

def get_all_leaf_photos():
    """Mengambil semua data foto daun, diurutkan dari yang terbaru."""
    query = "SELECT * FROM leaf_photos ORDER BY photo_date DESC, photo_time DESC, created_at DESC"
    return execute_query(query, fetch=True)
