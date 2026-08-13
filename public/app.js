// PulseNode Real-Time C++ System Monitor Dashboard Engine

let ws = null;
let reconnectTimer = null;
let frameCount = 0;
let lastFrameTime = performance.now();
const MAX_HISTORY = 30; // 30 history points on line charts

// Chart instances
let cpuChart = null;
let ramChart = null;
let netChart = null;

// Initialize Dashboard UI & Charts
document.addEventListener('DOMContentLoaded', () => {
    initCharts();
    connectWebSocket();

    // Stream Rate Selector Listener
    document.getElementById('rate-select').addEventListener('change', (e) => {
        const interval = parseInt(e.target.value);
        console.log(`Stream rate changed to ${interval} ms`);
        // Can send control command over WS if desired
    });
});

function connectWebSocket() {
    const statusBadge = document.getElementById('connection-status');
    const statusText = document.getElementById('status-text');

    statusBadge.className = 'status-badge connecting';
    statusText.textContent = 'Connecting';

    const protocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
    const wsUrl = `${protocol}//${window.location.host}`;

    try {
        ws = new WebSocket(wsUrl);

        ws.onopen = () => {
            console.log('[WEBSOCKET] Connected to PulseNode C++ Telemetry Server');
            statusBadge.className = 'status-badge connected';
            statusText.textContent = 'Live Stream';
            if (reconnectTimer) {
                clearInterval(reconnectTimer);
                reconnectTimer = null;
            }
        };

        ws.onmessage = (event) => {
            const now = performance.now();
            const latency = Math.round(now - lastFrameTime);
            lastFrameTime = now;
            document.getElementById('latency-text').textContent = `${latency} ms`;

            try {
                const data = JSON.parse(event.data);
                updateDashboard(data);
                frameCount++;
                document.getElementById('ticks-counter').textContent = `Metrics Streamed: ${frameCount} frames`;
            } catch (err) {
                console.error('[ERROR] Invalid JSON payload received:', err);
            }
        };

        ws.onclose = () => {
            console.warn('[WEBSOCKET] Connection closed. Retrying...');
            statusBadge.className = 'status-badge disconnected';
            statusText.textContent = 'Disconnected';
            document.getElementById('latency-text').textContent = '-- ms';
            scheduleReconnect();
        };

        ws.onerror = (err) => {
            console.error('[WEBSOCKET] Error:', err);
            ws.close();
        };

    } catch (e) {
        console.error('[WEBSOCKET] Exception:', e);
        scheduleReconnect();
    }
}

function scheduleReconnect() {
    if (!reconnectTimer) {
        reconnectTimer = setInterval(() => {
            console.log('[WEBSOCKET] Attempting reconnect...');
            connectWebSocket();
        }, 2000);
    }
}

// Chart.js Setup
function initCharts() {
    // 1. CPU Line Chart
    const cpuCtx = document.getElementById('cpuLineChart').getContext('2d');
    const cyanGradient = cpuCtx.createLinearGradient(0, 0, 0, 200);
    cyanGradient.addColorStop(0, 'rgba(6, 182, 212, 0.35)');
    cyanGradient.addColorStop(1, 'rgba(6, 182, 212, 0.0)');

    cpuChart = new Chart(cpuCtx, {
        type: 'line',
        data: {
            labels: Array(MAX_HISTORY).fill(''),
            datasets: [{
                label: 'CPU Usage %',
                data: Array(MAX_HISTORY).fill(0),
                borderColor: '#06b6d4',
                borderWidth: 2,
                backgroundColor: cyanGradient,
                fill: true,
                tension: 0.3,
                pointRadius: 0,
                pointHoverRadius: 5
            }]
        },
        options: {
            responsive: true,
            maintainAspectRatio: false,
            animation: false,
            scales: {
                y: {
                    min: 0,
                    max: 100,
                    grid: { color: 'rgba(255, 255, 255, 0.05)' },
                    ticks: { color: '#64748b', font: { family: 'JetBrains Mono' } }
                },
                x: { display: false }
            },
            plugins: { legend: { display: false } }
        }
    });

    // 2. RAM Donut Chart
    const ramCtx = document.getElementById('ramDonutChart').getContext('2d');
    ramChart = new Chart(ramCtx, {
        type: 'doughnut',
        data: {
            labels: ['Active', 'Wired', 'Compressed', 'Free'],
            datasets: [{
                data: [0, 0, 0, 100],
                backgroundColor: ['#a855f7', '#3b82f6', '#f59e0b', 'rgba(255, 255, 255, 0.08)'],
                borderWidth: 0,
                hoverOffset: 4
            }]
        },
        options: {
            responsive: true,
            maintainAspectRatio: false,
            cutout: '75%',
            animation: false,
            plugins: { legend: { display: false } }
        }
    });

    // 3. Network Bandwidth Dual Line Chart
    const netCtx = document.getElementById('networkLineChart').getContext('2d');
    const emeraldGradient = netCtx.createLinearGradient(0, 0, 0, 200);
    emeraldGradient.addColorStop(0, 'rgba(16, 185, 129, 0.25)');
    emeraldGradient.addColorStop(1, 'rgba(16, 185, 129, 0.0)');

    netChart = new Chart(netCtx, {
        type: 'line',
        data: {
            labels: Array(MAX_HISTORY).fill(''),
            datasets: [
                {
                    label: 'Download (RX)',
                    data: Array(MAX_HISTORY).fill(0),
                    borderColor: '#10b981',
                    borderWidth: 2,
                    backgroundColor: emeraldGradient,
                    fill: true,
                    tension: 0.3,
                    pointRadius: 0
                },
                {
                    label: 'Upload (TX)',
                    data: Array(MAX_HISTORY).fill(0),
                    borderColor: '#06b6d4',
                    borderWidth: 2,
                    fill: false,
                    tension: 0.3,
                    pointRadius: 0
                }
            ]
        },
        options: {
            responsive: true,
            maintainAspectRatio: false,
            animation: false,
            scales: {
                y: {
                    min: 0,
                    grid: { color: 'rgba(255, 255, 255, 0.05)' },
                    ticks: { color: '#64748b', font: { family: 'JetBrains Mono' } }
                },
                x: { display: false }
            },
            plugins: {
                legend: {
                    display: true,
                    labels: { color: '#94a3b8', font: { family: 'Outfit' } }
                }
            }
        }
    });
}

// Update Dashboard Data
function updateDashboard(data) {
    // 1. Static Metadata
    document.getElementById('host-name').textContent = data.host_name || 'Mac';
    document.getElementById('os-name').textContent = data.os_name || 'macOS';
    document.getElementById('cpu-model').textContent = data.cpu_model || 'Apple Silicon';
    
    // Format Uptime
    const uptimeSec = data.uptime_seconds || 0;
    const hours = Math.floor(uptimeSec / 3600);
    const mins = Math.floor((uptimeSec % 3600) / 60);
    const secs = uptimeSec % 60;
    document.getElementById('uptime-val').textContent = `${hours}h ${mins}m ${secs}s`;

    // 2. CPU Metrics
    const cpuOverall = data.cpu ? data.cpu.overall_percent : 0;
    document.getElementById('cpu-main-val').textContent = cpuOverall.toFixed(1);
    
    // Update CPU Chart
    cpuChart.data.datasets[0].data.push(cpuOverall);
    if (cpuChart.data.datasets[0].data.length > MAX_HISTORY) {
        cpuChart.data.datasets[0].data.shift();
    }
    cpuChart.update('none');

    // Update Cores Grid
    if (data.cpu && data.cpu.cores) {
        document.getElementById('cpu-cores-subtitle').textContent = `${data.cpu.num_cores} Physical & Logical Cores`;
        updateCoresGrid(data.cpu.cores);
    }

    // 3. RAM Metrics
    if (data.ram) {
        document.getElementById('ram-main-val').textContent = data.ram.used_percent.toFixed(1);
        document.getElementById('ram-used-gb').textContent = `${(data.ram.used_mb / 1024).toFixed(1)} GB`;

        document.getElementById('ram-used-mb').textContent = `${data.ram.active_mb} MB`;
        document.getElementById('ram-wired-mb').textContent = `${data.ram.wired_mb} MB`;
        document.getElementById('ram-compressed-mb').textContent = `${data.ram.compressed_mb} MB`;
        document.getElementById('ram-free-mb').textContent = `${data.ram.free_mb} MB`;

        // Update Donut Chart
        ramChart.data.datasets[0].data = [
            data.ram.active_mb,
            data.ram.wired_mb,
            data.ram.compressed_mb,
            data.ram.free_mb
        ];
        ramChart.update('none');
    }

    // 4. Network Metrics
    if (data.network) {
        const rxSpeed = data.network.rx_speed_kbps || 0;
        const txSpeed = data.network.tx_speed_kbps || 0;

        document.getElementById('net-rx-val').textContent = rxSpeed < 1024 ? rxSpeed.toFixed(1) : (rxSpeed / 1024).toFixed(2) + ' M';
        document.getElementById('net-tx-val').textContent = txSpeed < 1024 ? txSpeed.toFixed(1) : (txSpeed / 1024).toFixed(2) + ' M';

        netChart.data.datasets[0].data.push(rxSpeed);
        netChart.data.datasets[1].data.push(txSpeed);

        if (netChart.data.datasets[0].data.length > MAX_HISTORY) {
            netChart.data.datasets[0].data.shift();
            netChart.data.datasets[1].data.shift();
        }
        netChart.update('none');
    }

    // 5. Disk Metrics
    if (data.disk) {
        document.getElementById('disk-mount-sub').textContent = `Mount: ${data.disk.mount_point}`;
        document.getElementById('disk-used-pct').textContent = data.disk.used_percent.toFixed(1);
        document.getElementById('disk-used-gb-label').textContent = `${data.disk.used_gb.toFixed(1)} GB / ${data.disk.total_gb.toFixed(1)} GB`;
        document.getElementById('disk-fill').style.width = `${data.disk.used_percent}%`;

        document.getElementById('disk-read-val').textContent = `${data.disk.read_speed_kbps.toFixed(1)} KB/s`;
        document.getElementById('disk-write-val').textContent = `${data.disk.write_speed_kbps.toFixed(1)} KB/s`;
        document.getElementById('disk-free-gb-val').textContent = `${data.disk.free_gb.toFixed(1)} GB`;
    }

    // 6. Processes Table & Load Averages
    if (data.load_1m !== undefined) {
        document.getElementById('load-avg-val').textContent = 
            `${data.load_1m.toFixed(2)}, ${data.load_5m.toFixed(2)}, ${data.load_15m.toFixed(2)}`;
    }

    if (data.processes) {
        updateProcessTable(data.processes, data.ram ? data.ram.total_mb : 16384);
    }
}

// Render Core Load Bars
function updateCoresGrid(cores) {
    const grid = document.getElementById('cores-grid');
    
    // Create bars if count changed
    if (grid.children.length !== cores.length) {
        grid.innerHTML = '';
        cores.forEach((_, idx) => {
            const div = document.createElement('div');
            div.className = 'core-item';
            div.innerHTML = `
                <div class="core-header">
                    <span>Core ${idx}</span>
                    <span id="core-val-${idx}" class="core-val">0.0%</span>
                </div>
                <div class="core-bar">
                    <div id="core-fill-${idx}" class="core-fill" style="width: 0%;"></div>
                </div>
            `;
            grid.appendChild(div);
        });
    }

    // Update fill widths
    cores.forEach((pct, idx) => {
        const valSpan = document.getElementById(`core-val-${idx}`);
        const fillDiv = document.getElementById(`core-fill-${idx}`);
        if (valSpan && fillDiv) {
            valSpan.textContent = `${pct.toFixed(1)}%`;
            fillDiv.style.width = `${pct}%`;
        }
    });
}

// Render Process Table
function updateProcessTable(processes, totalRamMb) {
    const tbody = document.getElementById('proc-table-body');
    tbody.innerHTML = '';

    processes.forEach(p => {
        const row = document.createElement('tr');
        const ramPct = Math.min(100, (p.memory_mb / totalRamMb) * 100 * 10).toFixed(1); // Scale for visual visibility

        row.innerHTML = `
            <td>#${p.pid}</td>
            <td>${escapeHtml(p.name)}</td>
            <td>${p.memory_mb} MB</td>
            <td>
                <div class="table-bar-container">
                    <div class="table-bar-fill" style="width: ${Math.max(4, ramPct)}%;"></div>
                </div>
            </td>
        `;
        tbody.appendChild(row);
    });
}

function escapeHtml(str) {
    return str.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
}
