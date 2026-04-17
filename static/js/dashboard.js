// ==========================================
// dashboard.js — Pottery Monitoring System
// GSAP + ApexCharts + Typed.js + CountUp
// Disesuaikan untuk ESP32 Tembikar (Tekom C)
// ==========================================

const socket = io();

// Track ESP32 connection
let lastDataReceived = 0;
let espConnected = false;

// ====================== APEXCHARTS MINI SPARKLINES ======================
const miniCharts = {};
const chartColors = {
    'chart-temp-mini':  { line: '#738E6E', fill: 'rgba(115,142,110,0.18)' },
    'chart-hum-mini':   { line: '#3B72F2', fill: 'rgba(59,114,242,0.18)' },
    'chart-soil-mini':  { line: '#4B6E46', fill: 'rgba(75,110,70,0.18)' },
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
            type: 'area',
            height: 90,
            sparkline: { enabled: true },
            animations: {
                enabled: true,
                easing: 'easeinout',
                speed: 800,
                dynamicAnimation: {
                    enabled: true,
                    speed: 500
                }
            }
        },
        stroke: {
            curve: 'smooth',
            width: 2.5,
            colors: [colors.line]
        },
        fill: {
            type: 'gradient',
            gradient: {
                shadeIntensity: 1,
                opacityFrom: 0.4,
                opacityTo: 0.05,
                stops: [0, 95, 100],
                colorStops: [
                    { offset: 0, color: colors.line, opacity: 0.35 },
                    { offset: 100, color: colors.line, opacity: 0.02 }
                ]
            }
        },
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
    const target = parseFloat(endValue);
    const isFloat = String(endValue).includes('.');
    const obj = { val: current };

    gsap.to(obj, {
        val: target,
        duration: 0.8,
        ease: 'power2.out',
        onUpdate: () => {
            const display = isFloat ? obj.val.toFixed(1) : Math.round(obj.val);
            element.innerHTML = `${display}<small>${suffix}</small>`;
        },
        onComplete: () => {
            element.innerHTML = `${endValue}<small>${suffix}</small>`;
            // Pop animation
            gsap.fromTo(element, 
                { scale: 1.08 }, 
                { scale: 1, duration: 0.3, ease: 'back.out(2)' }
            );
        }
    });
}


// ====================== TYPED.JS FOR AI ======================
let typedInstance = null;

function typeAIText(text) {
    const el = document.getElementById('ai-typed-text');
    if (!el) return;

    // Destroy previous instance
    if (typedInstance) {
        typedInstance.destroy();
    }

    el.innerHTML = '';

    typedInstance = new Typed('#ai-typed-text', {
        strings: [`"${text}"`],
        typeSpeed: 20,
        showCursor: true,
        cursorChar: '▋',
        onComplete: (self) => {
            // Hide cursor after typing is done
            setTimeout(() => {
                const cursor = document.querySelector('.typed-cursor');
                if (cursor) {
                    gsap.to(cursor, { opacity: 0, duration: 0.5 });
                }
            }, 2000);
        }
    });
}


// ====================== UPDATE SENSOR CARDS ======================
let previousSensorData = {
    temperature: 0,
    humidity: 0,
    soil_moisture: 0,
    light: 0,
    water_level: 0,
};

// Activity log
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

function updateSensorCards(data) {
    // Update ESP32 connection status
    lastDataReceived = Date.now();
    if (!espConnected) {
        espConnected = true;
        updateESPStatus(true);
        addActivity('ESP32 Terhubung', 'Data sensor mulai diterima');
    }

    // Animate sensor values
    animateValue(document.getElementById('val-temp'), data.temperature, '°C');
    animateValue(document.getElementById('val-hum'), data.humidity, '%');
    animateValue(document.getElementById('val-soil'), data.soil_moisture, '%');

    // Push to mini charts
    pushChartData('chart-temp-mini', data.temperature);
    pushChartData('chart-hum-mini', data.humidity);
    pushChartData('chart-soil-mini', data.soil_moisture);

    // Update Solenoid Status
    updateSolenoidStatus(data.water_level);

    // Animate water level
    animateWaterLevel(previousSensorData.water_level, data.water_level);

    // Update system status
    const statusEl = document.getElementById('system-status-text');
    if (statusEl) {
        if (data.water_level < 25) {
            statusEl.innerText = 'Air Kritis!';
        } else if (data.soil_moisture < 35) {
            statusEl.innerText = 'Tanah Kering';
        } else {
            statusEl.innerText = 'Optimal';
        }
    }

    // Flash effect on sensor cards when data updates
    document.querySelectorAll('.sensor-card-modern').forEach((card, i) => {
        gsap.fromTo(card, 
            { borderColor: 'rgba(108, 142, 104, 0.5)' },
            { borderColor: 'rgba(108, 142, 104, 0.1)', duration: 1.5, delay: i * 0.1, ease: 'power2.out' }
        );
    });

    previousSensorData = { ...data };
}


// ====================== SOLENOID STATUS ======================
let prevSolenoidState = null;

function updateSolenoidStatus(waterLevel) {
    const valEl = document.getElementById('val-solenoid');
    const dotEl = document.getElementById('solenoid-dot');
    const descEl = document.getElementById('solenoid-desc');
    const iconEl = document.getElementById('solenoid-icon');
    const cardEl = document.getElementById('solenoid-card');

    // waterLevel < some threshold = solenoid MENGISI, otherwise TERTUTUP
    // Based on ESP32 logic: jarak > 20cm → MENGISI, else TERTUTUP
    // Since we receive water_level as percentage (0-100), low % means far distance
    const isFilling = waterLevel < 50; // Approximation: low water = solenoid active

    if (valEl) {
        if (isFilling) {
            valEl.innerHTML = 'MENGISI';
            valEl.style.color = '#4caf50';
        } else {
            valEl.innerHTML = 'TERTUTUP';
            valEl.style.color = '#f44336';
        }
    }

    if (dotEl) {
        dotEl.className = isFilling ? 'solenoid-dot active' : 'solenoid-dot closed';
    }

    if (descEl) {
        descEl.innerText = isFilling 
            ? 'Solenoid valve terbuka — air sedang mengisi tembikar' 
            : 'Solenoid valve tertutup — tembikar sudah terisi';
    }

    if (iconEl) {
        iconEl.className = isFilling 
            ? 'fa-solid fa-faucet-drip icon-solenoid filling' 
            : 'fa-solid fa-faucet-drip icon-solenoid';
    }

    // Activity on state change
    if (prevSolenoidState !== null && prevSolenoidState !== isFilling) {
        if (isFilling) {
            addActivity('Solenoid TERBUKA', 'Air mulai mengisi tembikar');
        } else {
            addActivity('Solenoid TERTUTUP', 'Tembikar sudah penuh');
        }
    }
    prevSolenoidState = isFilling;
}


// ====================== ESP32 CONNECTION STATUS ======================
function updateESPStatus(connected) {
    const iconEl = document.getElementById('esp-icon');
    const textEl = document.getElementById('esp-status-text');
    const ipEl = document.getElementById('esp-ip-text');

    if (connected) {
        if (iconEl) iconEl.style.color = '#4caf50';
        if (textEl) textEl.innerText = 'Online';
        if (ipEl) ipEl.innerText = 'ESP32 Terhubung';
    } else {
        if (iconEl) iconEl.style.color = '#f44336';
        if (textEl) textEl.innerText = 'Offline';
        if (ipEl) ipEl.innerText = 'ESP32 Tidak Terhubung';
    }
}

// Check ESP32 connectivity periodically
setInterval(() => {
    if (lastDataReceived > 0 && (Date.now() - lastDataReceived) > 15000) {
        if (espConnected) {
            espConnected = false;
            updateESPStatus(false);
            addActivity('ESP32 Terputus', 'Tidak ada data selama 15 detik');
        }
    }
    // Update last update time
    const lastEl = document.getElementById('esp-last-update');
    if (lastEl && lastDataReceived > 0) {
        const ago = Math.round((Date.now() - lastDataReceived) / 1000);
        if (ago < 5) {
            lastEl.innerText = 'Baru saja';
        } else {
            lastEl.innerText = `${ago} detik lalu`;
        }
    }
}, 2000);


// ====================== ANIMATED WATER LEVEL ======================
function animateWaterLevel(from, to) {
    const textEl = document.getElementById('val-water-text');
    const barEl = document.getElementById('val-water-bar');
    const jarakEl = document.getElementById('val-jarak');

    const obj = { val: from };

    gsap.to(obj, {
        val: to,
        duration: 1.2,
        ease: 'power3.out',
        onUpdate: () => {
            const cur = Math.round(obj.val);
            if (textEl) textEl.innerText = `${cur}% Kapasitas`;
            if (barEl) barEl.style.width = `${cur}%`;
        },
        onComplete: () => {
            if (textEl) textEl.innerText = `${to}% Kapasitas`;
            if (barEl) barEl.style.width = `${to}%`;
        }
    });

    // Update jarak display (approximate from percentage)
    // ESP32 maps: jarak 60cm→0%, jarak 20cm→100%
    if (jarakEl) {
        const jarakApprox = Math.round(60 - (to / 100) * 40);
        jarakEl.innerText = jarakApprox;
    }

    // Dynamic color based on level
    if (barEl) {
        if (to < 20) {
            barEl.style.background = 'linear-gradient(90deg, #F44F4F, #F23B3B)';
        } else if (to < 40) {
            barEl.style.background = 'linear-gradient(90deg, #F0A045, #E8872D)';
        } else {
            barEl.style.background = 'linear-gradient(90deg, #4FA4F4, #3B72F2)';
        }
    }
}


// ====================== UPDATE AI PANEL ======================
function updateAIPanel(ai_data) {
    const statusText = document.getElementById('ai-status');
    const newStatus = `Tanaman dalam kondisi ${ai_data.health_status.toLowerCase()}.`;

    // Animate status text change
    if (statusText && statusText.innerText !== newStatus) {
        gsap.to(statusText, {
            opacity: 0,
            y: -10,
            duration: 0.25,
            ease: 'power2.in',
            onComplete: () => {
                statusText.innerText = newStatus;
                gsap.to(statusText, {
                    opacity: 1,
                    y: 0,
                    duration: 0.4,
                    ease: 'back.out(1.5)'
                });
            }
        });
    }

    // Type the recommendation
    typeAIText(ai_data.recommendation_text);
}


// ====================== FETCH INITIAL DATA ======================
async function fetchHistory() {
    try {
        const response = await fetch('/api/history');
        const history = await response.json();

        if (history.length > 0) {
            const latest = history[0];
            updateSensorCards(latest);
        }
    } catch (error) {
        console.error("Gagal mengambil histori:", error);
    }
}


// ====================== SOCKET.IO EVENTS ======================
socket.on('connect', () => {
    console.log("✅ Connected to Real-time Stream");
});

socket.on('new_sensor_data', (data) => {
    updateSensorCards(data.sensor);
    updateAIPanel(data.ai);
});


// ====================== INIT ON LOAD ======================
document.addEventListener('DOMContentLoaded', () => {
    // Create ApexCharts mini sparklines (only 3 — no light chart)
    createMiniChart('chart-temp-mini');
    createMiniChart('chart-hum-mini');
    createMiniChart('chart-soil-mini');

    // Fetch initial data
    fetchHistory();

    // Initial AI typing effect
    typeAIText('Memuat rekomendasi dari sistem AI...');

    // Setup real-time clock & dynamic greeting
    function updateClock() {
        const now = moment();
        now.locale('id');

        const timeString = now.format('HH:mm:ss');
        const dateString = now.format('dddd, DD MMMM YYYY');

        const timeEl = document.getElementById('current-time');
        const dateEl = document.getElementById('current-date');

        if (timeEl) timeEl.innerText = timeString;
        if (dateEl) dateEl.innerText = dateString;

        // Dynamic greeting
        const hour = now.hour();
        let greeting = 'Selamat Pagi';
        if (hour >= 11 && hour < 15) greeting = 'Selamat Siang';
        else if (hour >= 15 && hour < 18) greeting = 'Selamat Sore';
        else if (hour >= 18 || hour < 4) greeting = 'Selamat Malam';

        const greetingEl = document.getElementById('greeting-text');
        if (greetingEl && greetingEl.innerText !== `${greeting}, Admin`) {
            // Animate greeting change
            gsap.to(greetingEl, {
                opacity: 0,
                x: -20,
                duration: 0.3,
                ease: 'power2.in',
                onComplete: () => {
                    greetingEl.innerText = `${greeting}, Admin`;
                    gsap.to(greetingEl, {
                        opacity: 1,
                        x: 0,
                        duration: 0.5,
                        ease: 'back.out(1.5)'
                    });
                }
            });
        }
    }

    updateClock();
    setInterval(updateClock, 1000);

    // Initial activity
    addActivity('Dashboard Dimuat', 'Menunggu koneksi ESP32');
});
