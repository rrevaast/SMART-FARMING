-- ============================================================
-- schema.sql - Struktur Database Smart Agriculture System
-- ============================================================

CREATE DATABASE IF NOT EXISTS smart_agriculture;
USE smart_agriculture;

-- 1. Tabel Utama: sensor_data
CREATE TABLE IF NOT EXISTS sensor_data (
    id INT AUTO_INCREMENT PRIMARY KEY,
    device_id VARCHAR(50) DEFAULT 'ESP32-001',
    soil_moisture FLOAT NOT NULL,
    water_level FLOAT NOT NULL,
    distance FLOAT DEFAULT 0,
    water_raw INT DEFAULT 0,
    soil_raw INT DEFAULT 0,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- 2. Tabel Peringatan (Alerts)
CREATE TABLE IF NOT EXISTS alerts (
    id INT AUTO_INCREMENT PRIMARY KEY,
    alert_type VARCHAR(50) NOT NULL,
    message TEXT NOT NULL,
    sensor_value FLOAT NOT NULL,
    sensor_data_id INT NULL,
    is_resolved BOOLEAN DEFAULT FALSE,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    resolved_at TIMESTAMP NULL
);

-- 3. Tabel Rekomendasi (Recommendations)
CREATE TABLE IF NOT EXISTS recommendations (
    id INT AUTO_INCREMENT PRIMARY KEY,
    health_status VARCHAR(50) NOT NULL,
    recommendation_text TEXT NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- 4. Tabel Laporan Harian (Daily Reports)
CREATE TABLE IF NOT EXISTS daily_reports (
    id INT AUTO_INCREMENT PRIMARY KEY,
    report_date DATE NOT NULL UNIQUE,
    avg_soil_moisture FLOAT,
    avg_water_level FLOAT,
    total_data_points INT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- 5. Tabel Laporan Mingguan (Weekly Reports)
CREATE TABLE IF NOT EXISTS weekly_reports (
    id INT AUTO_INCREMENT PRIMARY KEY,
    start_date DATE NOT NULL,
    end_date DATE NOT NULL,
    avg_soil_moisture FLOAT,
    avg_water_level FLOAT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- 6. Tabel Laporan Bulanan (Monthly Reports)
CREATE TABLE IF NOT EXISTS monthly_reports (
    id INT AUTO_INCREMENT PRIMARY KEY,
    report_month VARCHAR(7) NOT NULL UNIQUE, -- YYYY-MM
    avg_soil_moisture FLOAT,
    avg_water_level FLOAT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- 7. Tabel Pengumpulan Foto Daun (Leaf Photos)
CREATE TABLE IF NOT EXISTS leaf_photos (
    id INT AUTO_INCREMENT PRIMARY KEY,
    photo_date DATE NOT NULL,
    description TEXT,
    photo_path VARCHAR(255) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
