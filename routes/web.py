from flask import Blueprint, render_template

web_bp = Blueprint('web', __name__)

@web_bp.route('/')
def dashboard():
    """Tampilkan halaman dashboard utama."""
    from datetime import datetime
    hour = datetime.now().hour
    if 4 <= hour < 11:
        greeting = 'Selamat Pagi'
    elif 11 <= hour < 15:
        greeting = 'Selamat Siang'
    elif 15 <= hour < 18:
        greeting = 'Selamat Sore'
    else:
        greeting = 'Selamat Malam'
    return render_template('dashboard.html', greeting=greeting)

@web_bp.route('/reports')
def reports():
    """Tampilkan halaman laporan (Harian, Mingguan, Bulanan)."""
    return render_template('reports.html')

@web_bp.route('/alerts')
def alerts():
    """Tampilkan halaman log peringatan (Alerts)."""
    return render_template('alerts.html')

@web_bp.route('/settings')
def settings():
    """Tampilkan halaman pengaturan sistem."""
    return render_template('settings.html')

import os
from flask import request, redirect, url_for, flash
from werkzeug.utils import secure_filename
from models.leaf_photos import save_leaf_photo, get_all_leaf_photos

# Tentukan folder upload (di dalam static agar bisa diakses langsung)
UPLOAD_FOLDER = os.path.join('static', 'uploads', 'leaf_photos')
ALLOWED_EXTENSIONS = {'png', 'jpg', 'jpeg', 'gif'}

def allowed_file(filename):
    return '.' in filename and \
           filename.rsplit('.', 1)[1].lower() in ALLOWED_EXTENSIONS

@web_bp.route('/leaf-photos', methods=['GET', 'POST'])
def leaf_photos():
    """Tampilkan dan proses form pengumpulan foto daun."""
    if request.method == 'POST':
        # Cek apakah ada file yang diupload
        if 'photo' not in request.files:
            return "No file part", 400
        file = request.files['photo']
        
        # Jika user tidak memilih file
        if file.filename == '':
            return "No selected file", 400
            
        if file and allowed_file(file.filename):
            filename = secure_filename(file.filename)
            # Pastikan folder upload ada
            os.makedirs(UPLOAD_FOLDER, exist_ok=True)
            
            # Buat nama unik berdasarkan waktu untuk menghindari nama sama
            import time
            unique_filename = f"{int(time.time())}_{filename}"
            filepath = os.path.join(UPLOAD_FOLDER, unique_filename)
            
            # Simpan file secara fisik
            file.save(filepath)
            
            # Ambil data dari form
            photo_date   = request.form.get('photo_date')
            photo_time   = request.form.get('photo_time') or None
            description  = request.form.get('description')
            
            # Simpan path relatif ke database (agar mudah dipanggil di src img)
            db_filepath = f"uploads/leaf_photos/{unique_filename}"
            save_leaf_photo(photo_date, photo_time, description, db_filepath)
            
            # Redirect kembali ke halaman ini agar data tampil
            return redirect(url_for('web.leaf_photos'))

    # Jika GET request, ambil semua foto dan tampilkan
    from datetime import date, datetime
    now   = datetime.now()
    photos = get_all_leaf_photos()
    return render_template(
        'leaf_photos.html',
        photos=photos,
        now_date=now.strftime('%Y-%m-%d'),
        now_time=now.strftime('%H:%M')
    )
