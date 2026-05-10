# ============================================================
# models/db.py - Database connection helper
# ============================================================

import mysql.connector
from mysql.connector import Error
from config import Config


def get_connection():
    """Buat koneksi ke MySQL dan kembalikan connection object."""
    try:
        conn = mysql.connector.connect(
            host     = Config.DB_HOST,
            port     = Config.DB_PORT,
            user     = Config.DB_USER,
            password = Config.DB_PASSWORD,
            database = Config.DB_NAME,
            charset  = 'utf8mb4',
            autocommit = True
        )
        return conn
    except Error as e:
        print(f"[DB ERROR] Gagal koneksi ke MYSQL: {e}")
        raise


def execute_query(query, params=None, fetch=False, fetch_one=False):
    """
    Helper serba guna untuk query MySQL.
    
    Args:
        query     : SQL query string
        params    : tuple parameter untuk parameterized query
        fetch     : True jika butuh banyak baris (SELECT *)
        fetch_one : True jika butuh satu baris saja
    
    Returns:
        list/dict/int/None tergantung mode
    """
    conn   = get_connection()
    cursor = conn.cursor(dictionary=True)
    try:
        cursor.execute(query, params or ())
        if fetch:
            return cursor.fetchall()
        if fetch_one:
            return cursor.fetchone()
        return cursor.lastrowid
    finally:
        cursor.close()
        conn.close()
