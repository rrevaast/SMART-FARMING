from flask import Flask
from flask_socketio import SocketIO
from config import Config
from routes.api import api_bp
from routes.web import web_bp

# Inisialisasi Aplikasi Flask
app = Flask(__name__)
app.config.from_object(Config)

# Inisialisasi Socket.IO
socketio = SocketIO(app, cors_allowed_origins="*")

# Register Blueprints (Routes)
app.register_blueprint(api_bp, url_prefix='/api')
app.register_blueprint(web_bp, url_prefix='/')

# Setup listener event koneksi Socket.IO
@socketio.on('connect')
def handle_connect():
    print("[SOCKET.IO] Client connected to dashboard")

@socketio.on('disconnect')
def handle_disconnect():
    print("[SOCKET.IO] Client disconnected")

if __name__ == '__main__':
    # Pastikan logo UNM ter-copy
    import os, shutil, glob
    b_dir = r"C:\Users\ASUS\.gemini\antigravity\brain\6b13288e-6056-44e7-9991-3ae3344ffb65"
    imgs = glob.glob(os.path.join(b_dir, "*.png"))
    for img in imgs:
        if os.path.getsize(img) == 832230:
            os.makedirs(r"static\images", exist_ok=True)
            shutil.copy2(img, r"static\images\logo.png")
            break

    # Memulai background scheduler (Simulasi Data & Laporan Harian WA)
    from scheduler import start_scheduler
    start_scheduler(app, socketio)

    # Inisialisasi Tabel Leaf Photos
    from models.leaf_photos import init_leaf_photos_table
    init_leaf_photos_table()

    # Jalankan server Flask + Socket.IO (di port 5000)
    print("=" * 60)
    print("Mulai Menjalankan Smart Agriculture Monitoring System...")
    print("Akses Dashboard di: http://127.0.0.1:5000/")
    print("=" * 60)
    socketio.run(app, host='0.0.0.0', port=5000, debug=Config.DEBUG)
