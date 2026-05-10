// ==========================================
// dashboard.js — Smart Agriculture Dashboard
// GSAP + ApexCharts + Typed.js
// FIXED: HTTP polling fallback + field mapping
// ==========================================

const socket = io();

// Track ESP32 connection
let lastDataReceived = 0;
let espConnected = false;

// ====================== APEXCHARTS MINI SPARKLINES ======================
const miniCharts = {};
const chartColors = {
    'chart-soil-mini': { line: '#4B6E46', fill: 'rgba(75,110,70,0.18)' },
};

function createMiniChart(containerId) {
    const el = document.getElementById(containerId);
    if (!el) return null;
    const colors = chartColors[containerId];
    if (!colors) return null;

    const initialData = Array.from({length: 12}, () => Math.floor(Math.random() * 40) + 20);
    const options = {
        series: [{ data: initialData }],
        chart: {
            type: 'area', height: 90,
            sparkline: { enabled: true },
            animations: { enabled: true, easing: 'easeinout', speed: 800,
                dynamicAnimation: { enabled: true, speed: 500 } }
        },
        stroke: { curve: 'smooth', width: 2.5, colors: [colors.line] },
        fill: { type: 'gradient', gradient: {
            shadeIntensity: 1, opacityFrom: 0.4, opacityTo: 0.05, stops: [0, 95, 100],
            colorStops: [
                { offset: 0,   color: colors.line, opacity: 0.35 },
                { offset: 100, color: colors.line, opacity: 0.02 }
            ]
        }},
        tooltip: { enabled: false },
        colors: [colors.line]
    };

    const chart = new ApexCharts(el, options);
    chart.render();
    miniCharts[containerId] = chart;
    return chart;
}

function pushChartData(chartId, value) {
    const chart = miniCharts[chartId];
    if (!chart) return;
    const series = chart.w.config.series[0].data;
    const newData = [...series, value];
    if (newData.length > 20) newData.shift();
    chart.updateSeries([{ data: newData }]);
}


// ====================== ANIMATED COUNTER (GSAP) ======================
function animateValue(element, endValue, suffix) {
    if (!element) return;
    const current = parseFloat(element.textContent) || 0;
    const target  = parseFloat(endValue);
    if (isNaN(target)) return;
    const isFloat = String(endValue).includes('.');
    const obj = { val: current };

    gsap.to(obj, {
        val: target, duration: 0.8, ease: 'power2.out',
        onUpdate: () => {
            const display = isFloat ? obj.val.toFixed(1) : Math.round(obj.val);
            element.innerHTML = `${display}<small>${suffix}</small>`;
        },
        onComplete: () => {
            element.innerHTML = `${endValue}<small>${suffix}</small>`;
            gsap.fromTo(element, { scale: 1.08 }, { scale: 1, duration: 0.3, ease: 'back.out(2)' });
        }
    });
}


// ====================== TYPED.JS FOR AI ======================
let typedInstance = null;

function typeAIText(text) {
    const el = document.getElementById('ai-typed-text');
    if (!el) return;
    if (typedInstance) typedInstance.destroy();
    el.innerHTML = '';
    typedInstance = new Typed('#ai-typed-text', {
        strings: [`"${text}"`],
        typeSpeed: 22, showCursor: true, cursorChar: '▋',
        onComplete: () => {
            setTimeout(() => {
                const cursor = document.querySelector('.typed-cursor');
                if (cursor) gsap.to(cursor, { opacity: 0, duration: 0.5 });
            }, 2000);
        }
    });
}


// ====================== ACTIVITY LOG ======================
const activityLog = [];

function addActivity(title, desc) {
    const now = new Date();
    const timeStr = now.toLocaleTimeString('id-ID', { hour: '2-digit', minute: '2-digit' });
    activityLog.unshift({ title, desc, time: timeStr });
    if (activityLog.length > 5) activityLog.pop();

    const listEl = document.getElementById('activity-list');
    if (!listEl) return;
    listEl.innerHTML = activityLog.map(a => `
        <div class="activity-item">
            <h6>${a.title}</h6>
            <p>${a.desc} — ${a.time}</p>
        </div>
    `).join('');
}


// ====================== NORMALIZE SENSOR DATA ======================
// Data bisa datang dari Socket.IO (field: soil_moisture, water_level, ...)
// atau dari /api/latest / /api/history (field: soil_moisture, water_level, ...)
// Fungsi ini memastikan field names konsisten
function normalizeSensorData(raw) {
    return {
        soil_moisture: parseFloat(raw.soil_moisture),  // bisa -1 jika sensor belum terpasang
        water_level:   parseFloat(raw.water_level)   || 0,
        distance:      parseFloat(raw.distance)      || 0,
        water_raw:     parseInt(raw.water_raw)        || 0,
        soil_raw:      parseInt(raw.soil_raw)         || 0,
        // Validity flags dari ESP32 (default: valid untuk backward compat)
        soil_valid:         raw.soil_valid !== undefined ? !!raw.soil_valid : true,
        water_analog_valid: raw.water_analog_valid !== undefined ? !!raw.water_analog_valid : true,
    };
}


// ====================== UPDATE SENSOR CARDS ======================
let previousSensorData = {
    soil_moisture: 0, water_level: 0, distance: 0, water_raw: 0, soil_raw: 0
};

function updateSensorCards(rawData) {
    const data = normalizeSensorData(rawData);

    // Tandai data diterima
    lastDataReceived = Date.now();
    if (!espConnected) {
        espConnected = true;
        updateESPStatus(true);
        addActivity('ESP32 Terhubung', 'Data sensor mulai diterima');
    }

    // ── Deteksi sensor belum terpasang ──
    const soilDeployed  = data.soil_valid && data.soil_moisture >= 0 && data.soil_raw < 4000 && data.soil_raw > 100;
    const waterAnalogDeployed = data.water_analog_valid && data.water_raw > 50;

    // ==============================================================
    // 1. KELEMBABAN TANAH → Ring Gauge
    //    ESP32 field: soil_moisture (0-100%, atau -1 jika belum terpasang)
    // ==============================================================
    const ringEl = document.getElementById('ring-soil');
    const soilFooter = document.getElementById('rt-status-soil');
    const soilRawEl = document.getElementById('val-soil-raw');

    if (soilDeployed) {
        const soilPct = Math.max(0, Math.min(100, data.soil_moisture));
        animateValue(document.getElementById('val-soil'), Math.round(soilPct), '%');

        if (ringEl) {
            const pct    = Math.min(Math.max(soilPct, 0), 100);
            const offset = 301.6 - (301.6 * pct / 100);
            ringEl.style.strokeDashoffset = offset;
            if      (pct < 35) ringEl.style.stroke = '#f87171';
            else if (pct < 50) ringEl.style.stroke = '#fbbf24';
            else               ringEl.style.stroke = '#4ade80';
        }

        if (soilFooter) {
            if      (soilPct < 35) soilFooter.innerHTML = '<span class="rt-status-dot danger"></span> Tanah Kering – Segera Siram!';
            else if (soilPct < 50) soilFooter.innerHTML = '<span class="rt-status-dot warning"></span> Waspada – Kelembaban Rendah';
            else                   soilFooter.innerHTML = '<span class="rt-status-dot normal"></span> Normal – Tanah Lembab';
        }
        pushChartData('chart-soil-mini', soilPct);
    } else {
        // Sensor belum terpasang — tampilkan status informatif, bukan alarm
        const valEl = document.getElementById('val-soil');
        if (valEl) valEl.innerHTML = '--<small>%</small>';
        if (ringEl) {
            ringEl.style.strokeDashoffset = 301.6;  // ring kosong
            ringEl.style.stroke = '#666';
        }
        if (soilFooter) {
            soilFooter.innerHTML = '<span class="rt-status-dot" style="background:#fbbf24"></span> Sensor Belum Terpasang';
        }
    }
    if (soilRawEl) soilRawEl.innerText = data.soil_raw;


    // ==============================================================
    // 2. TANGKI ULTRASONIK → Tank Fill
    //    ESP32 field: distance (cm), water_level (0-100%)
    //    water_level dihitung ESP32: batasAman=20cm→100%, TANK_MAX=60cm→0%
    // ==============================================================
    const dist     = data.distance;
    const waterPct = data.water_level;

    animateValue(document.getElementById('val-jarak'), dist.toFixed(1), ' cm');

    // Tank fill visual — GUNAKAN water_level dari ESP32
    const tankFill = document.getElementById('rt-tank-fill');
    if (tankFill) tankFill.style.height = waterPct + '%';

    // Progress bar & teks
    animateWaterLevel(previousSensorData.water_level, waterPct);


    // ==============================================================
    // 3. ANALOG WATER (Remba) → Signal Bars
    //    ESP32 field: water_raw (ADC 0-4095)
    // ==============================================================
    const rawVal = data.water_raw;
    const waterAnalogText = document.getElementById('status-analog-water');

    if (waterAnalogDeployed) {
        animateValue(document.getElementById('val-water-raw'), rawVal, ' raw');

        let activeBars = 0;
        if      (rawVal > 3500) activeBars = 5;
        else if (rawVal > 2500) activeBars = 4;
        else if (rawVal > 1500) activeBars = 3;
        else if (rawVal > 500)  activeBars = 2;
        else if (rawVal > 100)  activeBars = 1;

        for (let i = 1; i <= 5; i++) {
            const bar = document.getElementById(`wbar-${i}`);
            if (bar) bar.classList.toggle('active', i <= activeBars);
        }

        if (waterAnalogText) {
            if      (rawVal > 1500) waterAnalogText.innerHTML = '<span style="color:#38bdf8">Terendam Air</span>';
            else if (rawVal > 500)  waterAnalogText.innerHTML = '<span style="color:#fbbf24">Lembab</span>';
            else                    waterAnalogText.innerHTML = '<span style="color:#f87171">Kering</span>';
        }
    } else {
        // Sensor belum terpasang
        const rawEl = document.getElementById('val-water-raw');
        if (rawEl) rawEl.innerHTML = '--<small> raw</small>';
        for (let i = 1; i <= 5; i++) {
            const bar = document.getElementById(`wbar-${i}`);
            if (bar) bar.classList.remove('active');
        }
        if (waterAnalogText) {
            waterAnalogText.innerHTML = '<span style="color:#fbbf24">Belum Terpasang</span>';
        }
    }


    // ==============================================================
    // 4. Summary Status Card
    // ==============================================================
    const statusEl = document.getElementById('system-status-text');
    if (statusEl) {
        if (!soilDeployed && !waterAnalogDeployed) statusEl.innerText = 'Sensor Belum Siap';
        else if (soilDeployed && data.soil_moisture < 35)             statusEl.innerText = 'Tanah Kering';
        else if (waterPct < 25)                                       statusEl.innerText = 'Air Kritis!';
        else                                                          statusEl.innerText = 'Optimal';
    }

    // Flash glow
    document.querySelectorAll('.rt-card').forEach((card, i) => {
        gsap.fromTo(card,
            { boxShadow: '0 0 20px rgba(74,222,128,0.3)' },
            { boxShadow: '0 0 0px rgba(74,222,128,0)', duration: 1.5, delay: i * 0.1, ease: 'power2.out' }
        );
    });

    previousSensorData = { ...data };
}


// ====================== ESP32 CONNECTION STATUS ======================
function updateESPStatus(connected) {
    const iconEl = document.getElementById('esp-icon');
    const textEl = document.getElementById('esp-status-text');
    const ipEl   = document.getElementById('esp-ip-text');

    if (connected) {
        if (iconEl) iconEl.style.color = '#4caf50';
        if (textEl) textEl.innerText   = 'Online';
        if (ipEl)   ipEl.innerText     = 'ESP32 Terhubung';
    } else {
        if (iconEl) iconEl.style.color = '#f44336';
        if (textEl) textEl.innerText   = 'Offline';
        if (ipEl)   ipEl.innerText     = 'ESP32 Tidak Terhubung';
    }
}

// Cek konektivitas tiap 2 detik
setInterval(() => {
    if (lastDataReceived > 0 && (Date.now() - lastDataReceived) > 15000) {
        if (espConnected) {
            espConnected = false;
            updateESPStatus(false);
            addActivity('ESP32 Terputus', 'Tidak ada data selama 15 detik');
        }
    }
    const lastEl = document.getElementById('esp-last-update');
    if (lastEl && lastDataReceived > 0) {
        const ago = Math.round((Date.now() - lastDataReceived) / 1000);
        lastEl.innerText = ago < 5 ? 'Baru saja' : `${ago} detik lalu`;
    }
}, 2000);


// ====================== ANIMATED WATER LEVEL ======================
function animateWaterLevel(from, to) {
    const textEl = document.getElementById('val-water-text');
    const barEl  = document.getElementById('val-water-bar');
    const obj = { val: parseFloat(from) || 0 };
    const target = parseFloat(to) || 0;

    gsap.to(obj, {
        val: target, duration: 1.2, ease: 'power3.out',
        onUpdate: () => {
            const cur = Math.round(obj.val);
            if (textEl) textEl.innerText = `${cur}%`;
            if (barEl)  barEl.style.width = `${cur}%`;
        },
        onComplete: () => {
            if (textEl) textEl.innerText = `${Math.round(target)}%`;
            if (barEl)  barEl.style.width = `${target}%`;
        }
    });

    if (barEl) {
        if      (target < 20) barEl.style.background = 'linear-gradient(90deg, #F44F4F, #F23B3B)';
        else if (target < 40) barEl.style.background = 'linear-gradient(90deg, #F0A045, #E8872D)';
        else                  barEl.style.background = 'linear-gradient(90deg, #4FA4F4, #3B72F2)';
    }
}


// ====================== UPDATE AI PANEL ======================
function updateAIPanel(ai_data) {
    if (!ai_data) return;

    const statusText = document.getElementById('ai-status');
    const healthStatus = ai_data.health_status || 'Normal';

    // Status color mapping
    let statusColor = '#4ade80'; // green
    let statusEmoji = '🟢';
    
    // Update cyber-plant animation state
    const plantEl = document.getElementById('cyber-plant');
    if (plantEl) {
        plantEl.className = 'cyber-plant-container'; // reset
        if (healthStatus === 'Bahaya')       plantEl.classList.add('plant-bahaya');
        else if (healthStatus === 'Waspada') plantEl.classList.add('plant-waspada');
        else                                 plantEl.classList.add('plant-normal');
    }

    if (healthStatus === 'Bahaya') {
        statusColor = '#f87171';
        statusEmoji = '🔴';
    } else if (healthStatus === 'Waspada') {
        statusColor = '#fbbf24';
        statusEmoji = '🟡';
    }

    const newStatus = `${statusEmoji} Kondisi tanaman: ${healthStatus}`;

    if (statusText && statusText.innerText !== newStatus) {
        statusText.style.color = statusColor;
        gsap.to(statusText, {
            opacity: 0, y: -10, duration: 0.25, ease: 'power2.in',
            onComplete: () => {
                statusText.innerText = newStatus;
                gsap.to(statusText, { opacity: 1, y: 0, duration: 0.4, ease: 'back.out(1.5)' });
            }
        });
    }

    // Parse recommendation_text (JSON array string)
    let recs = [];
    try {
        const parsed = JSON.parse(ai_data.recommendation_text);
        if (Array.isArray(parsed)) recs = parsed;
    } catch (e) {
        recs = [String(ai_data.recommendation_text || '')];
    }

    // Tampilkan rekomendasi pertama via Typed.js (animasi)
    if (recs.length > 0) {
        typeAIText(recs[0]);
    }

    // Tampilkan SEMUA rekomendasi sebagai daftar di bawahnya
    const recBox = document.getElementById('ai-recommendation');
    if (recBox && recs.length > 0) {
        // Hapus list lama jika ada
        let listEl = document.getElementById('ai-rec-list');
        if (!listEl) {
            listEl = document.createElement('ul');
            listEl.id = 'ai-rec-list';
            listEl.style.cssText = 'list-style:none;padding:0;margin:10px 0 0;';
            recBox.appendChild(listEl);
        }

        listEl.innerHTML = recs.map((r, i) => {
            const delay = i * 0.1;
            return `<li style="
                padding: 8px 12px;
                margin-bottom: 6px;
                border-radius: 10px;
                background: var(--accent-green-light, rgba(75,110,70,0.1));
                border-left: 3px solid ${statusColor};
                font-size: 0.82rem;
                color: var(--text-main, #333);
                line-height: 1.5;
                opacity: 0;
                transform: translateX(-10px);
            ">${r}</li>`;
        }).join('');

        // Animate each item in
        const items = listEl.querySelectorAll('li');
        items.forEach((item, i) => {
            gsap.to(item, {
                opacity: 1, x: 0,
                duration: 0.4,
                delay: 0.3 + (i * 0.15),
                ease: 'power2.out'
            });
        });
    }
}



// ====================== FETCH DATA TERBARU ======================
async function fetchLatestData() {
    try {
        const response = await fetch('/api/latest');
        if (response.status === 204) {
            addActivity('Menunggu ESP32', 'Belum ada data sensor masuk');
            return;
        }
        const payload = await response.json();
        if (payload && payload.sensor) {
            updateSensorCards(payload.sensor);
            if (payload.ai) updateAIPanel(payload.ai);
            addActivity('Data Awal Dimuat', 'Menampilkan data sensor terakhir');
        }
    } catch (error) {
        console.error('Gagal ambil data terbaru:', error);
        addActivity('Koneksi Gagal', 'Periksa server Flask berjalan');
    }
}


// ====================== HTTP POLLING FALLBACK ======================
// Jika Socket.IO putus atau lambat, polling /api/latest tiap 5 detik
// sebagai fallback agar dashboard PASTI update
let pollingInterval = null;

function startPollingFallback() {
    if (pollingInterval) return; // sudah jalan
    pollingInterval = setInterval(async () => {
        try {
            const response = await fetch('/api/latest');
            if (response.status === 204) return;
            const payload = await response.json();
            if (payload && payload.sensor) {
                updateSensorCards(payload.sensor);
                if (payload.ai) updateAIPanel(payload.ai);
            }
        } catch (e) {
            // silent fail — Socket.IO mungkin akan cover
        }
    }, 5000);
}


// ====================== SOCKET.IO EVENTS ======================
socket.on('connect', () => {
    console.log('✅ Terhubung ke Real-time Stream');
});

socket.on('disconnect', () => {
    console.warn('⚠️ Terputus dari server');
});

// Event utama: data baru dari ESP32
socket.on('new_sensor_data', (payload) => {
    if (payload.sensor) updateSensorCards(payload.sensor);
    if (payload.ai)     updateAIPanel(payload.ai);
});

// Event alert update
socket.on('alerts_updated', (payload) => {
    const countEl = document.getElementById('alert-count');
    if (countEl && payload.active_count !== undefined) {
        countEl.innerText = `${payload.active_count} Notifikasi`;
    }
});


// ====================== INIT ======================
document.addEventListener('DOMContentLoaded', () => {
    createMiniChart('chart-soil-mini');

    // Ambil data terakhir langsung
    fetchLatestData();

    // Mulai HTTP polling fallback (jaga-jaga Socket.IO lambat)
    startPollingFallback();

    typeAIText('Memuat rekomendasi dari sistem AI...');

    // Real-time clock
    moment.locale('id');
    function updateClock() {
        const now = moment();
        const timeEl = document.getElementById('current-time');
        const dateEl = document.getElementById('current-date');
        if (timeEl) timeEl.innerText = now.format('HH:mm:ss');
        if (dateEl) dateEl.innerText = now.format('dddd, DD MMMM YYYY');

        const hour = now.hour();
        let greeting = 'Selamat Pagi';
        if      (hour >= 11 && hour < 15) greeting = 'Selamat Siang';
        else if (hour >= 15 && hour < 18) greeting = 'Selamat Sore';
        else if (hour >= 18 || hour < 4)  greeting = 'Selamat Malam';

        const greetingEl = document.getElementById('greeting-text');
        const targetText = `${greeting}, Admin`;
        if (greetingEl && greetingEl.dataset.lastGreeting !== greeting) {
            greetingEl.dataset.lastGreeting = greeting;
            gsap.to(greetingEl, {
                opacity: 0, x: -20, duration: 0.3, ease: 'power2.in',
                onComplete: () => {
                    greetingEl.innerText = targetText;
                    gsap.to(greetingEl, { opacity: 1, x: 0, duration: 0.5, ease: 'back.out(1.5)' });
                }
            });
        }
    }
    updateClock();
    setInterval(updateClock, 1000);

    addActivity('Dashboard Dimuat', 'Menunggu koneksi ESP32');
});
