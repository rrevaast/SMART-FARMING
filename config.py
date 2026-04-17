# ============================================================
# config.py - Konfigurasi utama Smart Agriculture System
# ============================================================

import os

class Config:
    # ----------------------------------------------------------
    # Flask
    # ----------------------------------------------------------
    SECRET_KEY = os.getenv('SECRET_KEY', 'smart-agri-secret-2024')
    DEBUG = os.getenv('DEBUG', 'True') == 'True'
    ENABLE_SIMULATOR = True  # Ubah ke False jika sudah menggunakan alat ESP32 asli
    ENABLE_IRRIGATION_SIMULATOR = True  # Ubah ke True untuk test simulasi pompa irigasi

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
        'temperature': {
            'normal':  (0, 30),     # 0–30°C = Normal
            'waspada': (30, 35),    # 30–35°C = Waspada
            'bahaya':  (35, 999),   # >35°C = Bahaya
        },
        'humidity': {
            'normal':  (50, 80),
            'waspada': (40, 50),
            'bahaya':  (0, 40),
        },
        'soil_moisture': {
            'normal':  (50, 100),
            'waspada': (35, 50),
            'bahaya':  (0, 35),
        },
        'light': {
            'normal':  (5000, 50000),
            'waspada': (50000, 70000),
            'bahaya':  (70000, 999999),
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
        'temperature_high':   35,   # °C → terlalu panas
        'water_level_low':    25,   # % → isi tangki
        'humidity_low':       40,   # % → kelembaban rendah
    }

    # Cooldown alert WhatsApp (detik) agar tidak spam
    WA_COOLDOWN_SECONDS = 300   # 5 menit
