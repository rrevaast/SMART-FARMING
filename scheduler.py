# ============================================================
# scheduler.py - Background Scheduler untuk:
#   1. Simulasi data sensor otomatis (untuk demo/testing)
#   2. Laporan harian otomatis ke WhatsApp
# ============================================================

import random
import json
from datetime import datetime
from threading import Thread
import time


def simulate_sensor_data(app, socketio):
    """
    Simulasi pembacaan sensor setiap 10 detik.
    Berguna saat ESP32 belum terhubung.
    Data akan disimpan ke database dan di-emit ke dashboard.
    """
    from models.sensor import save_sensor_data
    from models.recommendations import save_recommendation
    from ai_engine.rules import analyze_sensor_data

    with app.app_context():
        while True:
            try:
                # Generate data sensor simulasi (mirip kondisi nyata)
                data = {
                    "soil_moisture": round(random.uniform(20, 90), 0),
                    "water_level":   round(random.uniform(15, 95), 0),
                    "distance":      round(random.uniform(5, 20), 1),
                    "water_raw":     random.randint(1500, 3000),
                    "soil_raw":      random.randint(1500, 3000),
                }

                # Simpan ke database
                sensor_id = save_sensor_data(data)

                # Jalankan AI analysis
                ai_result = analyze_sensor_data(data)
                save_recommendation(ai_result['health_status'], ai_result['recommendation_text'])

                # Emit ke dashboard via Socket.IO
                socket_data = {
                    "sensor": data,
                    "ai": ai_result
                }
                socketio.emit('new_sensor_data', socket_data)

                print(f"[SIMULATOR] Data #{sensor_id} → Tanah: {data['soil_moisture']}% | Air: {data['water_level']}%")

            except Exception as e:
                print(f"[SIMULATOR ERROR] {e}")

            time.sleep(10)  # Kirim data setiap 10 detik


def send_daily_report(app):
    """
    Kirim laporan ringkasan harian ke WhatsApp.
    Dijalankan otomatis setiap hari jam 07:00 pagi.
    """
    from models.sensor import get_sensor_stats_today
    from notifications.whatsapp import send_whatsapp_alert

    with app.app_context():
        while True:
            now = datetime.now()
            
            # Cek apakah sekarang jam 07:00 (toleransi 1 menit)
            if now.hour == 7 and now.minute == 0:
                try:
                    stats = get_sensor_stats_today()

                    if stats and stats.get('data_points', 0) > 0:
                        report = f"📊 *LAPORAN HARIAN SMART AGRICULTURE*\n"
                        report += f"📅 Tanggal: {now.strftime('%d %B %Y')}\n"
                        report += f"📊 *Ringkasan Kondisi*:\n"
                        report += f"🌱 Kelembaban Tanah: *{stats.get('avg_soil_moisture', 0)}%*\n"
                        report += f"🚰 Level Air Tangki: *{stats.get('avg_water_level', 0)}%*\n\n"
                        report += f"📈 Total Data Point: {stats.get('data_points', 0)}\n"
                        report += f"━━━━━━━━━━━━━━━━━━━━━━\n"
                        report += f"_Smart Agriculture Monitoring System_"

                        success = send_whatsapp_alert(report)
                        if success:
                            print(f"[DAILY REPORT] Laporan harian berhasil dikirim ke WhatsApp!")
                        else:
                            print(f"[DAILY REPORT] Gagal mengirim laporan harian.")
                    else:
                        print("[DAILY REPORT] Tidak ada data hari ini. Laporan dilewati.")

                except Exception as e:
                    print(f"[DAILY REPORT ERROR] {e}")

                # Tunggu 61 detik agar tidak double-send di menit yang sama
                time.sleep(61)
            else:
                # Cek setiap 30 detik
                time.sleep(30)


def send_report_now(app):
    """
    Kirim laporan instan (bisa dipanggil manual dari API).
    """
    from models.sensor import get_sensor_stats_today
    from notifications.whatsapp import send_whatsapp_alert

    with app.app_context():
        stats = get_sensor_stats_today()
        now = datetime.now()

        if stats and stats.get('data_points', 0) > 0:
            report = f"📊 *LAPORAN SMART AGRICULTURE*\n"
            report += f"📅 {now.strftime('%d %B %Y, %H:%M')}\n"
            report += f"📊 *Berikut Status Tembikar Hari Ini*:\n\n"
            report += f"🌱 Kelembaban Tanah: *{stats.get('avg_soil_moisture', 0)}%*\n"
            report += f"🚰 Level Air: *{stats.get('avg_water_level', 0)}%*\n\n"
            report += f"📈 Total Data: {stats.get('data_points', 0)} pembacaan\n"
            report += f"━━━━━━━━━━━━━━━━━━━━━━\n"
            report += f"_Laporan ini dikirim otomatis_"

            return send_whatsapp_alert(report)
        else:
            print("[REPORT] Belum ada data sensor hari ini.")
            return False


def start_scheduler(app, socketio):
    """Mulai semua background thread."""
    
    # Thread 1: Simulator sensor data (berjalan terus setiap 10 detik)
    if app.config.get('ENABLE_SIMULATOR', False):
        sim_thread = Thread(target=simulate_sensor_data, args=(app, socketio), daemon=True)
        sim_thread.start()
        print("[SCHEDULER] ✅ Simulator sensor data aktif (setiap 10 detik)")
    else:
        print("[SCHEDULER] ℹ️ Simulator nonaktif. Menunggu data dari ESP32 asli.")

    report_thread = Thread(target=send_daily_report, args=(app,), daemon=True)
    report_thread.start()
    print("[SCHEDULER] ✅ Laporan harian otomatis aktif (jam 07:00 WIB)")
