import json

def analyze_sensor_data(data: dict) -> dict:
    """
    Sistem AI Berbasis Aturan (Rule-Based) untuk Menganalisis Kondisi Tanaman.
    
    Args:
        data: Dictionary berisi data sensor (temperature, humidity, soil_moisture, light, water_level)
    Returns:
        Dictionary dengan 'health_status' dan 'recommendation_text'
    """
    
    status = "Normal"
    recommendations = []
    
    # 1. Analisis Kelembaban Tanah
    if data['soil_moisture'] < 40:
        recommendations.append("Tanah kering. Segera lakukan penyiraman tanaman.")
        if data['soil_moisture'] < 30:
            status = "Bahaya"
        elif status == "Normal":
            status = "Waspada"
    elif data['soil_moisture'] > 80:
        recommendations.append("Tanah terlalu basah. Kurangi penyiraman atau periksa drainase.")
        if status == "Normal":
            status = "Waspada"

    # 2. Analisis Suhu Udara
    if data['temperature'] > 32:
        recommendations.append("Suhu terlalu panas. Tingkatkan irigasi atau berikan peneduh.")
        if data['temperature'] > 35:
            status = "Bahaya"
        elif status == "Normal":
            status = "Waspada"
    elif data['temperature'] < 15:
        recommendations.append("Suhu terlalu dingin. Gunakan pemanas sirkulasi jika memungkinkan.")

    # 3. Analisis Intensitas Cahaya
    if data['light'] > 70000:
        recommendations.append("Intensitas cahaya terlalu tinggi. Gunakan jaring shading (peneduh).")
    elif data['light'] < 5000:
        recommendations.append("Cahaya kurang. Pertimbangkan lampu pertumbuhan tambahan.")

    # 4. Analisis Tangki Air
    if data['water_level'] < 30:
        recommendations.append("Level air tangki rendah. Segera isi ulang tangki penyiraman.")
        if status == "Normal":
            status = "Waspada"

    # Tentukan rekomendasi akhir
    if not recommendations:
        recommendations.append("Kondisi optimal. Pertahankan pemeliharaan rutin.")
        
    return {
        "health_status": status,
        "recommendation_text": json.dumps(recommendations, ensure_ascii=False)
    }

