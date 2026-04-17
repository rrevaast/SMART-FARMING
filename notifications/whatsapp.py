import requests
from config import Config

def send_whatsapp_alert(message: str) -> bool:
    """
    Kirim pesan WhatsApp menggunakan Fonnte API (Indonesia).
    Mengembalikan True jika berhasil, False jika gagal.
    
    Daftar di: https://fonnte.com
    """
    phone = Config.FONNTE_TARGET
    token = Config.FONNTE_TOKEN

    if not phone or not token or token == 'YOUR_FONNTE_TOKEN':
        print("[WA NOTIF] Konfigurasi Fonnte belum diset. Pesan tidak dikirim.")
        print(f"[WA NOTIF MESSAGE]: {message}")
        return False

    url = "https://api.fonnte.com/send"
    headers = {
        "Authorization": token
    }
    payload = {
        "target": phone,
        "message": message,
    }

    try:
        response = requests.post(url, headers=headers, data=payload, timeout=10)
        result = response.json()
        
        if result.get("status"):
            print("[WA NOTIF] Berhasil mengirim pesan WhatsApp via Fonnte.")
            return True
        else:
            print(f"[WA NOTIF] Gagal kirim. Respon Fonnte: {result}")
            return False
    except requests.exceptions.RequestException as e:
        print(f"[WA ERROR] Terjadi kesalahan saat menghubungi Fonnte: {e}")
        return False
