# ============================================================
# config.py - Konfigurasi utama Smart Agriculture System
# ============================================================

import os

class Config:
    # ----------------------------------------------------------
    # Flask
    # ----------------------------------------------------------
    SECRET_KEY = os.getenv('SECRET_KEY', 'smart-agri-secret-2024')
    DEBUG = os.getenv('DEBUG', 'True') == 'False'
    ENABLE_SIMULATOR = False  # Ubah ke False jika sudah menggunakan alat ESP32 asli

    # ----------------------------------------------------------
    # MySQL Database
    # Ganti dengan kredensial MySQL Anda!
    # ----------------------------------------------------------
    DB_HOST     = os.getenv('DB_HOST',     'localhost')
    DB_PORT     = int(os.getenv('DB_PORT', 3306))
    DB_USER     = os.getenv('DB_USER',     'root') 
    DB_PASSWORD = os.getenv('DB_PASSWORD', '')  # kosong karena tanpa password
    DB_NAME     = os.getenv('DB_NAME',     'smart_agriculture')

    # ----------------------------------------------------------
    # WhatsApp via Fonnte (Indonesia)
    # Daftar di: https://fonnte.com
    # ----------------------------------------------------------
    FONNTE_TARGET = os.getenv('FONNTE_TARGET', '6282293993517')
    FONNTE_TOKEN  = os.getenv('FONNTE_TOKEN',  'MEddWxSWA9XhEU3Pb54G')

    # ----------------------------------------------------------
    # Threshold Sensor (batas normal / waspada / bahaya)
    # ----------------------------------------------------------
    THRESHOLDS = {
        'soil_moisture': {
            'normal':  (50, 100),
            'waspada': (35, 50),
            'bahaya':  (0, 35),
        },
        'water_level': {
            'normal':  (30, 100),
            'waspada': (25, 30),
            'bahaya':  (0, 25),
        },
    }

    # Alert trigger thresholds (untuk notif WhatsApp)
    ALERT_THRESHOLDS = {
        'soil_moisture_low':  35,   # % → siram segera
        'water_level_low':    25,   # % → isi tangki
    }

    # Cooldown alert WhatsApp (detik) agar tidak spam
    WA_COOLDOWN_SECONDS = 300   # 5 menit
