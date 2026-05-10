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
    soil_moisture   FLOAT           NOT NULL COMMENT 'Kelembaban tanah (%)',
    water_level     FLOAT           NOT NULL COMMENT 'Level air tangki (%)',
    distance        FLOAT           DEFAULT 0 COMMENT 'Jarak sensor HC-SR04 (cm)',
    water_raw       INT             DEFAULT 0 COMMENT 'Nilai ADC water sensor',
    soil_raw        INT             DEFAULT 0 COMMENT 'Nilai ADC capacitive soil',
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
    avg_soil_moisture   FLOAT,
    min_soil_moisture   FLOAT,
    max_soil_moisture   FLOAT,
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
    avg_soil_moisture   FLOAT,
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
    avg_soil_moisture   FLOAT,
    min_soil_moisture   FLOAT,
    max_soil_moisture   FLOAT,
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
        avg_soil_moisture, min_soil_moisture, max_soil_moisture,
        avg_water_level, min_water_level, max_water_level,
        total_alerts, data_points
    )
    SELECT
        p_date,
        ROUND(AVG(s.soil_moisture),2),ROUND(MIN(s.soil_moisture),2),ROUND(MAX(s.soil_moisture),2),
        ROUND(AVG(s.water_level), 2), ROUND(MIN(s.water_level), 2), ROUND(MAX(s.water_level), 2),
        (SELECT COUNT(*) FROM alerts a
            JOIN sensor_data sd ON a.sensor_data_id = sd.id
            WHERE DATE(sd.created_at) = p_date),
        COUNT(*)
    FROM sensor_data s
    WHERE DATE(s.created_at) = p_date
    ON DUPLICATE KEY UPDATE
        avg_soil_moisture = VALUES(avg_soil_moisture),
        avg_water_level   = VALUES(avg_water_level),
        total_alerts      = VALUES(total_alerts),
        data_points       = VALUES(data_points);
END$$
DELIMITER ;

-- ------------------------------------------------------------
-- Sample data untuk testing
-- ------------------------------------------------------------
INSERT INTO sensor_data (soil_moisture, water_level, distance, water_raw, soil_raw, device_id, created_at) VALUES
(55.0, 78.0, 10.0, 2000, 2500, 'ESP32-001', NOW() - INTERVAL 5 MINUTE),
(52.0, 76.0, 11.2, 1950, 2600, 'ESP32-001', NOW() - INTERVAL 4 MINUTE),
(48.0, 75.0, 12.0, 1920, 2700, 'ESP32-001', NOW() - INTERVAL 3 MINUTE),
(45.0, 74.0, 12.5, 1900, 2750, 'ESP32-001', NOW() - INTERVAL 2 MINUTE),
(38.0, 72.0, 13.7, 1850, 2900, 'ESP32-001', NOW() - INTERVAL 1 MINUTE),
(32.0, 68.0, 15.0, 1800, 3050, 'ESP32-001', NOW());
