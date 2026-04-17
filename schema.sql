-- ============================================================
-- schema.sql - Struktur Database Smart Agriculture System
-- ============================================================

CREATE DATABASE IF NOT EXISTS smart_agriculture;
USE smart_agriculture;

-- 1. Tabel Utama: sensor_data
CREATE TABLE IF NOT EXISTS sensor_data (
    id INT AUTO_INCREMENT PRIMARY KEY,
    device_id VARCHAR(50) DEFAULT 'ESP32-001',
    temperature FLOAT NOT NULL,
    humidity FLOAT NOT NULL,
    soil_moisture FLOAT NOT NULL,
    light FLOAT NOT NULL,
    water_level FLOAT NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- 2. Tabel Peringatan (Alerts)
CREATE TABLE IF NOT EXISTS alerts (
    id INT AUTO_INCREMENT PRIMARY KEY,
    alert_type VARCHAR(50) NOT NULL,
    message TEXT NOT NULL,
    sensor_value FLOAT NOT NULL,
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
    avg_temperature FLOAT,
    avg_humidity FLOAT,
    avg_soil_moisture FLOAT,
    avg_light FLOAT,
    avg_water_level FLOAT,
    total_data_points INT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- 5. Tabel Log Irigasi (Irrigation Logs)
CREATE TABLE IF NOT EXISTS irrigation_logs (
    id INT AUTO_INCREMENT PRIMARY KEY,
    device_id VARCHAR(50) DEFAULT 'ESP32-RELAY-001',
    relay_status BOOLEAN NOT NULL,
    trigger_type VARCHAR(50) NOT NULL,
    duration INT,
    scheduled_time TIME,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_created_at (created_at),
    INDEX idx_relay_status (relay_status)
);

-- 6. Tabel Jadwal Irigasi (Irrigation Schedules)
CREATE TABLE IF NOT EXISTS irrigation_schedules (
    id INT PRIMARY KEY DEFAULT 1,
    schedule_hour INT NOT NULL,
    schedule_minute INT NOT NULL,
    is_active BOOLEAN DEFAULT TRUE,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CONSTRAINT single_schedule CHECK (id = 1)
);

-- 5. Tabel Laporan Mingguan (Weekly Reports)
CREATE TABLE IF NOT EXISTS weekly_reports (
    id INT AUTO_INCREMENT PRIMARY KEY,
    start_date DATE NOT NULL,
    end_date DATE NOT NULL,
    avg_temperature FLOAT,
    avg_humidity FLOAT,
    avg_soil_moisture FLOAT,
    avg_light FLOAT,
    avg_water_level FLOAT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- 6. Tabel Laporan Bulanan (Monthly Reports)
CREATE TABLE IF NOT EXISTS monthly_reports (
    id INT AUTO_INCREMENT PRIMARY KEY,
    report_month VARCHAR(7) NOT NULL UNIQUE, -- YYYY-MM
    avg_temperature FLOAT,
    avg_humidity FLOAT,
    avg_soil_moisture FLOAT,
    avg_light FLOAT,
    avg_water_level FLOAT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
