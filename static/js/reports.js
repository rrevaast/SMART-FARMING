// ==========================================
// reports.js — Enhanced with ApexCharts
// ==========================================

document.addEventListener('DOMContentLoaded', () => {
    fetchTodayStats();
    fetchHistoryData();
});

async function fetchTodayStats() {
    try {
        const response = await fetch('/api/stats/today');
        const stats = await response.json();
        
        if (stats && stats.data_points > 0) {
            // Animate stats with GSAP
            animateStatValue('avg-soil', stats.avg_soil_moisture, '%');
            animateStatValue('avg-water', stats.avg_water_level, '%');
        } else {
            document.getElementById('history-table-body').innerHTML = `<tr><td colspan="6" class="text-center py-4 text-muted">Belum ada data sensor hari ini.</td></tr>`;
        }
    } catch (error) {
        console.error("Gagal mengambil statistik hari ini:", error);
    }
}

function animateStatValue(elementId, value, suffix) {
    const el = document.getElementById(elementId);
    if (!el || typeof gsap === 'undefined') {
        el.innerText = `${value}${suffix}`;
        return;
    }

    const obj = { val: 0 };
    gsap.to(obj, {
        val: value,
        duration: 1.2,
        ease: 'power2.out',
        delay: 0.3,
        onUpdate: () => {
            el.innerText = `${obj.val.toFixed(1)}${suffix}`;
        },
        onComplete: () => {
            el.innerText = `${value}${suffix}`;
            gsap.fromTo(el, { scale: 1.1 }, { scale: 1, duration: 0.3, ease: 'back.out(2)' });
        }
    });
}

async function fetchHistoryData() {
    try {
        const response = await fetch('/api/history');
        const history = await response.json();
        
        const tbody = document.getElementById('history-table-body');
        tbody.innerHTML = '';
        
        if (history.length === 0) {
            tbody.innerHTML = `<tr><td colspan="6" class="text-center py-4 text-muted">Belum ada data.</td></tr>`;
            return;
        }

        const reversedHistory = history.reverse();

        // Build trend chart with ApexCharts
        buildTrendChart(reversedHistory);

        // Build table with staggered row animation
        reversedHistory.forEach((row, index) => {
            const timeStr = moment(row.created_at).format('DD MMM, HH:mm:ss');
            
            const tr = document.createElement('tr');
            tr.style.opacity = '0';
            tr.style.transform = 'translateX(-20px)';
            tr.innerHTML = `
                <td class="ps-4 fw-bold" style="color: #6C8E68; font-size: 0.9rem;">${timeStr}</td>
                <td><span class="val-badge soil">${row.soil_moisture}%</span></td>
                <td><span class="val-badge water">${row.water_level}%</span></td>
                <td><span class="val-badge dist">${row.distance !== null && row.distance !== undefined ? row.distance : 0} cm</span></td>
                <td><span class="val-badge raw">${row.water_raw !== null && row.water_raw !== undefined ? row.water_raw : 0}</span></td>
                <td class="pe-4"><span class="val-badge raw-soil">${row.soil_raw !== null && row.soil_raw !== undefined ? row.soil_raw : 0}</span></td>
            `;
            tbody.appendChild(tr);

            // Stagger animate rows
            if (typeof gsap !== 'undefined') {
                gsap.to(tr, {
                    opacity: 1,
                    x: 0,
                    duration: 0.4,
                    delay: 0.5 + (index * 0.03),
                    ease: 'power2.out'
                });
            } else {
                tr.style.opacity = '1';
                tr.style.transform = 'none';
            }
        });
        
    } catch (error) {
        console.error("Gagal mengambil histori:", error);
        document.getElementById('history-table-body').innerHTML = `<tr><td colspan="6" class="text-center py-4 text-danger">Gagal memuat data. Periksa koneksi backend.</td></tr>`;
    }
}


function buildTrendChart(data) {
    const chartEl = document.getElementById('report-trend-chart');
    if (!chartEl || typeof ApexCharts === 'undefined') return;

    // Prepare data arrays
    const categories = data.map(d => moment(d.created_at).format('HH:mm'));
    const soilData = data.map(d => d.soil_moisture);
    const waterData = data.map(d => d.water_level);
    const distData = data.map(d => d.distance || 0);

    const options = {
        series: [
            { name: 'Tanah (%)', data: soilData },
            { name: 'Air Tangki (%)', data: waterData },
            { name: 'Jarak (cm)', data: distData }
        ],
        chart: {
            type: 'area',
            height: 300,
            toolbar: { show: true },
            animations: {
                enabled: true,
                easing: 'easeinout',
                speed: 1000,
                animateGradually: {
                    enabled: true,
                    delay: 200
                },
                dynamicAnimation: {
                    enabled: true,
                    speed: 400
                }
            },
            fontFamily: 'Inter, sans-serif'
        },
        colors: ['#4B6E46', '#3B72F2', '#E65100'],
        stroke: {
            curve: 'smooth',
            width: 2.5
        },
        fill: {
            type: 'gradient',
            gradient: {
                shadeIntensity: 1,
                opacityFrom: 0.35,
                opacityTo: 0.05,
                stops: [0, 95, 100]
            }
        },
        xaxis: {
            categories: categories,
            labels: {
                style: { fontSize: '11px', colors: '#7E8D85' },
                rotate: -45,
                rotateAlways: false
            },
            tickAmount: 10
        },
        yaxis: {
            labels: {
                style: { fontSize: '11px', colors: '#7E8D85' }
            }
        },
        tooltip: {
            theme: 'light',
            x: { format: 'HH:mm' }
        },
        legend: {
            position: 'top',
            horizontalAlign: 'left',
            fontSize: '12px'
        },
        grid: {
            borderColor: '#f0f0f0',
            strokeDashArray: 4
        }
    };

    const chart = new ApexCharts(chartEl, options);
    chart.render();
}
