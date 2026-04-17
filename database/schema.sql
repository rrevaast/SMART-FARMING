-- ============================================================
-- Smart Agriculture Monitoring System - Database Schema
-- ============================================================

CREATE DATABASE IF NOT EXISTS smart_agriculture
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE smart_agriculture;

-- ------------------------------------------------------------
-- Tabel: sensor_data
-- Menyimpan semua data sensor dari ESP32
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS sensor_data (
    id              INT AUTO_INCREMENT PRIMARY KEY,
    temperature     FLOAT           NOT NULL COMMENT 'Suhu udara (°C)',
    humidity        FLOAT           NOT NULL COMMENT 'Kelembaban udara (%)',
    soil_moisture   FLOAT           NOT NULL COMMENT 'Kelembaban tanah (%)',
    light           FLOAT           NOT NULL COMMENT 'Intensitas cahaya (lux)',
    water_level     FLOAT           NOT NULL COMMENT 'Level air tangki (%)',
    device_id       VARCHAR(50)     DEFAULT 'ESP32-001',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_created_at (created_at),
    INDEX idx_device_id  (device_id)
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- Tabel: alerts
-- Menyimpan riwayat alert / peringatan kritis
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS alerts (
    id              INT AUTO_INCREMENT PRIMARY KEY,
    sensor_data_id  INT             NOT NULL,
    alert_type      VARCHAR(50)     NOT NULL COMMENT 'e.g. LOW_SOIL, HIGH_TEMP, LOW_WATER',
    alert_level     ENUM('WASPADA','BAHAYA') NOT NULL,
    message         TEXT            NOT NULL,
    is_sent_wa      TINYINT(1)      DEFAULT 0 COMMENT 'Status WhatsApp terkirim',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (sensor_data_id) REFERENCES sensor_data(id) ON DELETE CASCADE,
    INDEX idx_alert_type  (alert_type),
    INDEX idx_created_at  (created_at)
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- Tabel: recommendations
-- Menyimpan rekomendasi AI per pembacaan sensor
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS recommendations (
    id              INT AUTO_INCREMENT PRIMARY KEY,
    sensor_data_id  INT             NOT NULL,
    plant_status    VARCHAR(30)     NOT NULL COMMENT 'SEHAT | PERLU PERHATIAN | KRITIS',
    recommendations JSON            NOT NULL COMMENT 'Array rekomendasi tindakan',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (sensor_data_id) REFERENCES sensor_data(id) ON DELETE CASCADE,
    INDEX idx_created_at (created_at)
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- Tabel: daily_reports
-- Agregasi harian (diisi oleh scheduled task / on-demand)
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS daily_reports (
    id                  INT AUTO_INCREMENT PRIMARY KEY,
    report_date         DATE        NOT NULL UNIQUE,
    avg_temperature     FLOAT,
    min_temperature     FLOAT,
    max_temperature     FLOAT,
    avg_humidity        FLOAT,
    min_humidity        FLOAT,
    max_humidity        FLOAT,
    avg_soil_moisture   FLOAT,
    min_soil_moisture   FLOAT,
    max_soil_moisture   FLOAT,
    avg_light           FLOAT,
    min_light           FLOAT,
    max_light           FLOAT,
    avg_water_level     FLOAT,
    min_water_level     FLOAT,
    max_water_level     FLOAT,
    total_alerts        INT         DEFAULT 0,
    data_points         INT         DEFAULT 0,
    created_at          DATETIME    DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_report_date (report_date)
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- Tabel: weekly_reports
-- Agregasi mingguan
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS weekly_reports (
    id                  INT AUTO_INCREMENT PRIMARY KEY,
    year                INT         NOT NULL,
    week_number         INT         NOT NULL,
    week_start          DATE        NOT NULL,
    week_end            DATE        NOT NULL,
    avg_temperature     FLOAT,
    avg_humidity        FLOAT,
    avg_soil_moisture   FLOAT,
    avg_light           FLOAT,
    avg_water_level     FLOAT,
    total_alerts        INT         DEFAULT 0,
    data_points         INT         DEFAULT 0,
    created_at          DATETIME    DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uk_year_week (year, week_number),
    INDEX idx_week_start (week_start)
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- Tabel: monthly_reports
-- Agregasi bulanan
-- ------------------------------------------------------------
CREATE TABLE IF NOT EXISTS monthly_reports (
    id                  INT AUTO_INCREMENT PRIMARY KEY,
    year                INT         NOT NULL,
    month               INT         NOT NULL,
    avg_temperature     FLOAT,
    min_temperature     FLOAT,
    max_temperature     FLOAT,
    avg_humidity        FLOAT,
    min_humidity        FLOAT,
    max_humidity        FLOAT,
    avg_soil_moisture   FLOAT,
    min_soil_moisture   FLOAT,
    max_soil_moisture   FLOAT,
    avg_light           FLOAT,
    avg_water_level     FLOAT,
    total_alerts        INT         DEFAULT 0,
    data_points         INT         DEFAULT 0,
    created_at          DATETIME    DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uk_year_month (year, month)
) ENGINE=InnoDB;

-- ------------------------------------------------------------
-- View: v_sensor_latest
-- Mempermudah query data sensor terbaru
-- ------------------------------------------------------------
CREATE OR REPLACE VIEW v_sensor_latest AS
SELECT * FROM sensor_data
ORDER BY created_at DESC
LIMIT 1;

-- ------------------------------------------------------------
-- Stored Procedure: sp_generate_daily_report
-- Generate laporan harian untuk tanggal tertentu
-- ------------------------------------------------------------
DELIMITER $$
CREATE PROCEDURE IF NOT EXISTS sp_generate_daily_report(IN p_date DATE)
BEGIN
    INSERT INTO daily_reports (
        report_date,
        avg_temperature, min_temperature, max_temperature,
        avg_humidity, min_humidity, max_humidity,
        avg_soil_moisture, min_soil_moisture, max_soil_moisture,
        avg_light, min_light, max_light,
        avg_water_level, min_water_level, max_water_level,
        total_alerts, data_points
    )
    SELECT
        p_date,
        ROUND(AVG(s.temperature), 2), ROUND(MIN(s.temperature), 2), ROUND(MAX(s.temperature), 2),
        ROUND(AVG(s.humidity), 2),    ROUND(MIN(s.humidity), 2),    ROUND(MAX(s.humidity), 2),
        ROUND(AVG(s.soil_moisture),2),ROUND(MIN(s.soil_moisture),2),ROUND(MAX(s.soil_moisture),2),
        ROUND(AVG(s.light), 2),       ROUND(MIN(s.light), 2),       ROUND(MAX(s.light), 2),
        ROUND(AVG(s.water_level), 2), ROUND(MIN(s.water_level), 2), ROUND(MAX(s.water_level), 2),
        (SELECT COUNT(*) FROM alerts a
            JOIN sensor_data sd ON a.sensor_data_id = sd.id
            WHERE DATE(sd.created_at) = p_date),
        COUNT(*)
    FROM sensor_data s
    WHERE DATE(s.created_at) = p_date
    ON DUPLICATE KEY UPDATE
        avg_temperature   = VALUES(avg_temperature),
        min_temperature   = VALUES(min_temperature),
        max_temperature   = VALUES(max_temperature),
        avg_humidity      = VALUES(avg_humidity),
        avg_soil_moisture = VALUES(avg_soil_moisture),
        avg_light         = VALUES(avg_light),
        avg_water_level   = VALUES(avg_water_level),
        total_alerts      = VALUES(total_alerts),
        data_points       = VALUES(data_points);
END$$
DELIMITER ;

-- ------------------------------------------------------------
-- Sample data untuk testing
-- ------------------------------------------------------------
INSERT INTO sensor_data (temperature, humidity, soil_moisture, light, water_level, device_id, created_at) VALUES
(28.5, 65.0, 55.0, 12000, 78.0, 'ESP32-001', NOW() - INTERVAL 5 MINUTE),
(29.0, 63.0, 52.0, 13500, 76.0, 'ESP32-001', NOW() - INTERVAL 4 MINUTE),
(30.2, 61.0, 48.0, 15000, 75.0, 'ESP32-001', NOW() - INTERVAL 3 MINUTE),
(31.5, 60.0, 45.0, 16000, 74.0, 'ESP32-001', NOW() - INTERVAL 2 MINUTE),
(32.8, 58.0, 38.0, 18000, 72.0, 'ESP32-001', NOW() - INTERVAL 1 MINUTE),
(33.5, 55.0, 32.0, 20000, 68.0, 'ESP32-001', NOW());
