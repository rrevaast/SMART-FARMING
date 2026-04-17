from flask import Blueprint, render_template

web_bp = Blueprint('web', __name__)

@web_bp.route('/')
def dashboard():
    """Tampilkan halaman dashboard utama."""
    return render_template('dashboard.html')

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
