import json
from config import Config

def analyze_sensor_data(data: dict) -> dict:
    """
    Sistem AI Berbasis Aturan (Rule-Based) untuk Smart Agriculture.
    Menganalisis SEMUA data sensor real-time dan memberikan
    rekomendasi spesifik berdasarkan kondisi aktual.

    PENTING: Sensor yang belum terpasang (soil_moisture = -1, water_raw ≤ 50)
    TIDAK akan memicu alert "Bahaya" — hanya pesan info bahwa sensor perlu dipasang.
    """
    status = "Normal"
    recommendations = []
    alerts = []

    thresh = Config.THRESHOLDS
    alert_thresh = Config.ALERT_THRESHOLDS

    # ── Ambil semua nilai sensor ─────────────────────────────────
    sm       = float(data.get('soil_moisture', 0))   # kelembaban tanah (%)
    wl       = float(data.get('water_level', 0))     # level air tangki (%)
    dist     = float(data.get('distance', 0))        # jarak ultrasonik (cm)
    w_raw    = int(data.get('water_raw', 0))         # ADC sensor air analog
    s_raw    = int(data.get('soil_raw', 0))          # ADC soil raw (rata-rata)

    # ── Validasi sensor ──────────────────────────────────────────
    # Flag dari ESP32 (jika tersedia), atau deteksi dari nilai ADC
    soil_valid       = bool(data.get('soil_valid', 1))   # default: valid (backward compat)
    water_analog_ok  = bool(data.get('water_analog_valid', 1))
    dist_valid       = dist > 1.0

    # Fallback deteksi: jika soil_moisture = -1 → sensor belum terpasang
    if sm < 0:
        soil_valid = False
        sm = 0  # normalisasi agar tidak crash di perhitungan

    # Fallback deteksi: jika soil_raw extreme → belum terpasang
    if s_raw >= 4000 or s_raw <= 100:
        soil_valid = False

    # Fallback deteksi: water analog
    if w_raw <= 50:
        water_analog_ok = False

    # ═════════════════════════════════════════════════════════════
    # 1. ANALISIS KELEMBABAN TANAH
    # ═════════════════════════════════════════════════════════════
    if not soil_valid:
        # Sensor belum terpasang — JANGAN trigger alert
        recommendations.append(
            f"📡 Sensor kelembaban tanah belum terpasang (ADC: {s_raw}). "
            f"Masukkan sensor ke dalam tanah untuk mendapatkan pembacaan yang akurat."
        )
    elif sm < alert_thresh['soil_moisture_low']:  # < 35%
        alerts.append({
            "type": "critical_soil",
            "msg": f"Tanah terlalu kering ({sm:.0f}%)",
            "val": sm
        })
        recommendations.append(
            f"⚠️ KRITIS: Kelembaban tanah hanya {sm:.0f}% (ADC: {s_raw}). "
            f"Tanaman berisiko layu. Segera lakukan penyiraman manual "
            f"atau periksa sistem irigasi tembikar."
        )
        status = "Bahaya"

    elif sm < thresh['soil_moisture']['waspada'][1]:  # < 50%
        recommendations.append(
            f"🟡 Kelembaban tanah {sm:.0f}% (ADC: {s_raw}) — mulai mengering. "
            f"Pantau dalam 30 menit ke depan. Jika terus turun, siapkan penyiraman."
        )
        if status == "Normal":
            status = "Waspada"

    elif sm < 70:
        recommendations.append(
            f"🌱 Kelembaban tanah {sm:.0f}% — cukup baik untuk pertumbuhan. "
            f"Tanaman mendapat kelembaban yang memadai."
        )
    else:
        recommendations.append(
            f"✅ Kelembaban tanah {sm:.0f}% — sangat optimal! "
            f"Kondisi ideal untuk pertumbuhan tanaman."
        )

    # ═════════════════════════════════════════════════════════════
    # 2. ANALISIS TANGKI AIR (ULTRASONIK)
    # ═════════════════════════════════════════════════════════════
    if not dist_valid:
        recommendations.append(
            f"📡 Sensor ultrasonik belum terbaca (jarak: {dist:.1f} cm). "
            f"Periksa koneksi kabel HC-SR04 ke ESP32."
        )
    else:
        if wl < alert_thresh['water_level_low']:  # < 25%
            alerts.append({
                "type": "critical_water",
                "msg": f"Level air tangki sangat rendah ({wl:.0f}%)",
                "val": wl
            })
            recommendations.append(
                f"⚠️ KRITIS: Tangki air hanya terisi {wl:.0f}% "
                f"(jarak sensor: {dist:.1f} cm). "
                f"Segera isi ulang tangki untuk menjaga sistem irigasi tetap berjalan."
            )
            status = "Bahaya"

        elif wl < thresh['water_level']['waspada'][1]:  # < 30%
            recommendations.append(
                f"🟡 Level tangki {wl:.0f}% (jarak: {dist:.1f} cm) — "
                f"mendekati batas minimum. Siapkan pengisian ulang air."
            )
            if status == "Normal":
                status = "Waspada"

        elif wl < 60:
            recommendations.append(
                f"💧 Level tangki {wl:.0f}% (jarak: {dist:.1f} cm) — "
                f"cukup untuk beberapa jam ke depan."
            )
        else:
            recommendations.append(
                f"✅ Tangki air terisi {wl:.0f}% (jarak: {dist:.1f} cm) — "
                f"persediaan air mencukupi."
            )

    # ═════════════════════════════════════════════════════════════
    # 3. ANALISIS SENSOR AIR ANALOG (REMBA / TETES AIR)
    # ═════════════════════════════════════════════════════════════
    if not water_analog_ok:
        # Sensor belum terpasang — JANGAN trigger alert
        recommendations.append(
            f"📡 Sensor air analog belum terpasang (ADC: {w_raw}). "
            f"Pastikan sensor terendam atau terhubung dengan benar."
        )
    elif w_raw > 2000:
        recommendations.append(
            f"💦 Sensor air analog membaca {w_raw} (tinggi) — "
            f"area rembesan terdeteksi basah, distribusi air berjalan baik."
        )
    elif w_raw > 500:
        recommendations.append(
            f"💧 Sensor air analog: {w_raw} (sedang) — "
            f"ada sedikit kelembaban terdeteksi di area rembesan."
        )
    else:
        recommendations.append(
            f"🔸 Sensor air analog: {w_raw} (rendah) — "
            f"area rembesan kering. Periksa aliran air dari tembikar."
        )

    # ═════════════════════════════════════════════════════════════
    # 4. CROSS-CHECK: Korelasi antar sensor
    # ═════════════════════════════════════════════════════════════
    # Hanya lakukan cross-check jika KEDUA sensor valid
    if soil_valid and dist_valid:
        # Jika tangki penuh tapi tanah kering → tembikar mungkin tersumbat
        if wl > 60 and sm < 35:
            recommendations.append(
                f"🔍 Anomali: Tangki penuh ({wl:.0f}%) tapi tanah kering ({sm:.0f}%). "
                f"Kemungkinan sistem kapilaritas tembikar tersumbat atau tidak berfungsi."
            )

        # Jika tangki kosong dan tanah basah → air mungkin dari hujan
        if wl < 15 and sm > 70:
            recommendations.append(
                f"🌧️ Tangki hampir kosong ({wl:.0f}%) namun tanah sangat lembab ({sm:.0f}%). "
                f"Kemungkinan tanaman mendapat air dari sumber lain (hujan/manual)."
            )

    # ═════════════════════════════════════════════════════════════
    # 5. RINGKASAN STATUS
    # ═════════════════════════════════════════════════════════════
    if status == "Normal" and not recommendations:
        recommendations.append(
            "✅ Semua sensor dalam kondisi optimal. Sistem berjalan dengan baik."
        )

    return {
        "health_status": status,
        "recommendation_text": json.dumps(recommendations, ensure_ascii=False),
        "alerts": alerts
    }
