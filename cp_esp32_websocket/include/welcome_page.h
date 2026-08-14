#ifndef WELCOME_PAGE_H
#define WELCOME_PAGE_H

#include <Arduino.h>

const char WELCOME_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32-C3 Realtime Control Hub</title>
  <style>
    :root {
      --bg-dark: #0b0f19;
      --card-bg: rgba(22, 31, 48, 0.7);
      --card-border: rgba(255, 255, 255, 0.08);
      --primary: #00f2fe;
      --primary-glow: rgba(0, 242, 254, 0.35);
      --accent: #4facfe;
      --success: #10b981;
      --success-glow: rgba(16, 185, 129, 0.35);
      --warning: #f59e0b;
      --danger: #ef4444;
      --danger-glow: rgba(239, 68, 68, 0.35);
      --text-main: #f3f4f6;
      --text-muted: #9ca3af;
    }

    * {
      box-sizing: border-box;
      margin: 0;
      padding: 0;
      font-family: system-ui, -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
    }

    body {
      background-color: var(--bg-dark);
      color: var(--text-main);
      min-height: 100vh;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: flex-start;
      padding: 1.5rem 1rem;
      position: relative;
      overflow-x: hidden;
    }

    /* Ambient Glowing Background Orbs */
    body::before, body::after {
      content: '';
      position: absolute;
      border-radius: 50%;
      filter: blur(90px);
      z-index: -1;
      pointer-events: none;
    }
    body::before {
      width: 280px;
      height: 280px;
      background: radial-gradient(circle, rgba(0,242,254,0.18) 0%, rgba(79,172,254,0.05) 70%);
      top: -50px;
      left: -60px;
    }
    body::after {
      width: 320px;
      height: 320px;
      background: radial-gradient(circle, rgba(127,0,255,0.15) 0%, rgba(0,242,254,0.04) 70%);
      bottom: -60px;
      right: -60px;
    }

    .container {
      width: 100%;
      max-width: 480px;
      display: flex;
      flex-direction: column;
      gap: 1.25rem;
    }

    /* Header Bar */
    .header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 0.75rem 1rem;
      background: var(--card-bg);
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      border: 1px solid var(--card-border);
      border-radius: 16px;
    }

    .brand {
      display: flex;
      align-items: center;
      gap: 0.75rem;
    }

    .brand-icon {
      width: 38px;
      height: 38px;
      background: linear-gradient(135deg, var(--primary), var(--accent));
      border-radius: 10px;
      display: flex;
      align-items: center;
      justify-content: center;
      box-shadow: 0 0 15px var(--primary-glow);
    }
    .brand-icon svg {
      width: 22px;
      height: 22px;
      fill: #0b0f19;
    }

    .brand-title h1 {
      font-size: 1.05rem;
      font-weight: 700;
      letter-spacing: -0.01em;
      background: linear-gradient(90deg, #ffffff, #d1d5db);
      -webkit-background-clip: text;
      -webkit-text-fill-color: transparent;
    }
    .brand-title p {
      font-size: 0.75rem;
      color: var(--text-muted);
    }

    .status-badge {
      display: inline-flex;
      align-items: center;
      gap: 0.4rem;
      padding: 0.35rem 0.7rem;
      border-radius: 20px;
      font-size: 0.75rem;
      font-weight: 600;
      transition: all 0.3s ease;
    }
    .status-badge.ws-connected {
      background: rgba(16, 185, 129, 0.12);
      border: 1px solid rgba(16, 185, 129, 0.25);
      color: var(--success);
    }
    .status-badge.ws-disconnected {
      background: rgba(245, 158, 11, 0.12);
      border: 1px solid rgba(245, 158, 11, 0.25);
      color: var(--warning);
    }

    .pulse-dot {
      width: 7px;
      height: 7px;
      border-radius: 50%;
      background-color: currentColor;
      box-shadow: 0 0 8px currentColor;
      animation: pulse 2s infinite;
    }

    @keyframes pulse {
      0% { transform: scale(0.95); opacity: 0.8; }
      50% { transform: scale(1.25); opacity: 1; }
      100% { transform: scale(0.95); opacity: 0.8; }
    }

    /* Hero Glass Card */
    .hero-card {
      background: linear-gradient(135deg, rgba(255,255,255,0.05) 0%, rgba(255,255,255,0.01) 100%);
      backdrop-filter: blur(20px);
      -webkit-backdrop-filter: blur(20px);
      border: 1px solid var(--card-border);
      border-radius: 20px;
      padding: 1.5rem;
      text-align: center;
      position: relative;
      overflow: hidden;
    }
    .hero-card::after {
      content: '';
      position: absolute;
      top: 0; left: 0; right: 0; height: 2px;
      background: linear-gradient(90deg, transparent, var(--primary), transparent);
    }
    .hero-title {
      font-size: 1.4rem;
      font-weight: 700;
      margin-bottom: 0.4rem;
      color: #fff;
    }
    .hero-sub {
      font-size: 0.85rem;
      color: var(--text-muted);
      margin-bottom: 1rem;
    }
    .ip-box {
      display: inline-flex;
      align-items: center;
      gap: 0.5rem;
      padding: 0.4rem 0.9rem;
      background: rgba(0, 0, 0, 0.3);
      border: 1px solid rgba(255, 255, 255, 0.1);
      border-radius: 10px;
      font-family: monospace;
      font-size: 0.9rem;
      color: var(--primary);
    }

    /* Grid Layout for Telemetry */
    .grid {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 0.85rem;
    }

    .card {
      background: var(--card-bg);
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      border: 1px solid var(--card-border);
      border-radius: 16px;
      padding: 1rem;
      display: flex;
      flex-direction: column;
      gap: 0.5rem;
      transition: transform 0.2s ease, border-color 0.2s ease;
    }
    .card:hover {
      border-color: rgba(255, 255, 255, 0.18);
      transform: translateY(-2px);
    }

    .card-header {
      display: flex;
      align-items: center;
      gap: 0.5rem;
      color: var(--text-muted);
      font-size: 0.75rem;
      font-weight: 600;
      text-transform: uppercase;
      letter-spacing: 0.05em;
    }
    .card-header svg {
      width: 16px;
      height: 16px;
      fill: var(--primary);
    }

    .card-value {
      font-size: 1.25rem;
      font-weight: 700;
      color: #fff;
    }
    .card-sub {
      font-size: 0.75rem;
      color: var(--text-muted);
    }

    /* Progress Bar */
    .progress-bar-bg {
      width: 100%;
      height: 6px;
      background: rgba(255, 255, 255, 0.1);
      border-radius: 3px;
      overflow: hidden;
      margin-top: 0.2rem;
    }
    .progress-bar-fill {
      height: 100%;
      width: 0%;
      background: linear-gradient(90deg, var(--primary), var(--accent));
      border-radius: 3px;
      transition: width 0.4s ease;
    }

    /* Interactive Controls Card */
    .control-card {
      background: var(--card-bg);
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      border: 1px solid var(--card-border);
      border-radius: 16px;
      padding: 1.25rem;
      display: flex;
      flex-direction: column;
      gap: 1rem;
    }

    .control-row {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding-bottom: 0.75rem;
      border-bottom: 1px solid rgba(255, 255, 255, 0.06);
    }
    .control-row:last-child {
      padding-bottom: 0;
      border-bottom: none;
    }

    .control-label {
      display: flex;
      flex-direction: column;
    }
    .control-title {
      font-size: 0.9rem;
      font-weight: 600;
      color: #fff;
    }
    .control-desc {
      font-size: 0.75rem;
      color: var(--text-muted);
    }

    /* Modern Toggle Switch */
    .switch {
      position: relative;
      display: inline-block;
      width: 50px;
      height: 26px;
    }
    .switch input {
      opacity: 0;
      width: 0;
      height: 0;
    }
    .slider {
      position: absolute;
      cursor: pointer;
      top: 0; left: 0; right: 0; bottom: 0;
      background-color: rgba(255, 255, 255, 0.15);
      transition: .3s ease;
      border-radius: 26px;
      border: 1px solid rgba(255, 255, 255, 0.1);
    }
    .slider:before {
      position: absolute;
      content: "";
      height: 18px;
      width: 18px;
      left: 3px;
      bottom: 3px;
      background-color: white;
      transition: .3s ease;
      border-radius: 50%;
    }
    input:checked + .slider {
      background-color: var(--success);
      box-shadow: 0 0 12px var(--success-glow);
    }
    input:checked + .slider:before {
      transform: translateX(24px);
    }

    /* Buttons */
    .btn {
      display: inline-flex;
      align-items: center;
      justify-content: center;
      gap: 0.5rem;
      padding: 0.6rem 1.2rem;
      border-radius: 12px;
      font-size: 0.85rem;
      font-weight: 600;
      border: none;
      cursor: pointer;
      transition: all 0.2s ease;
      text-decoration: none;
    }
    .btn-primary {
      background: linear-gradient(135deg, var(--primary), var(--accent));
      color: #0b0f19;
      box-shadow: 0 4px 15px var(--primary-glow);
    }
    .btn-primary:hover {
      opacity: 0.9;
      transform: translateY(-1px);
    }
    .btn-danger {
      background: rgba(239, 68, 68, 0.15);
      color: var(--danger);
      border: 1px solid rgba(239, 68, 68, 0.3);
    }
    .btn-danger:hover {
      background: rgba(239, 68, 68, 0.25);
      box-shadow: 0 0 12px var(--danger-glow);
    }

    .action-group {
      display: flex;
      gap: 0.75rem;
    }
    .action-group .btn {
      flex: 1;
    }

    /* Footer */
    .footer {
      text-align: center;
      font-size: 0.75rem;
      color: var(--text-muted);
      margin-top: 0.5rem;
    }

    @media (max-width: 400px) {
      .grid {
        grid-template-columns: 1fr;
      }
    }
  </style>
</head>
<body>

  <div class="container">
    <!-- Header -->
    <header class="header">
      <div class="brand">
        <div class="brand-icon">
          <svg viewBox="0 0 24 24"><path d="M12 2L2 7l10 5 10-5-10-5zM2 17l10 5 10-5M2 12l10 5 10-5"/></svg>
        </div>
        <div class="brand-title">
          <h1>ESP32-C3 SuperMini</h1>
          <p>Realtime Control Hub</p>
        </div>
      </div>
      <div class="status-badge ws-disconnected" id="ws-status-badge">
        <span class="pulse-dot"></span>
        <span id="ws-status-text">Connecting...</span>
      </div>
    </header>

    <!-- Hero Greeting -->
    <section class="hero-card">
      <h2 class="hero-title">WebSocket Connected ⚡</h2>
      <p class="hero-sub">Full-duplex real-time control via ws://192.168.4.1:81</p>
      <div class="ip-box">
        <span>AP Gateway:</span>
        <strong id="ap-ip">192.168.4.1</strong>
      </div>
    </section>

    <!-- Controls -->
    <section class="control-card">
      <div class="control-row">
        <div class="control-label">
          <span class="control-title">Blue Status LED (GPIO 8)</span>
          <span class="control-desc" id="led-desc">Toggle GPIO 8 Blue LED</span>
        </div>
        <label class="switch">
          <input type="checkbox" id="led-toggle" onchange="toggleLED(this.checked)">
          <span class="slider"></span>
        </label>
      </div>

      <div class="control-row">
        <div class="control-label">
          <span class="control-title">Hardware Button (GPIO 0)</span>
          <span class="control-desc" id="btn-desc">BOOT Button: Released</span>
        </div>
        <div class="status-badge" id="btn-badge" style="background: rgba(255, 255, 255, 0.08); border: 1px solid rgba(255, 255, 255, 0.15); color: var(--text-muted);">
          <span class="pulse-dot" id="btn-dot" style="background-color: var(--text-muted);"></span>
          <span id="btn-status-text">RELEASED</span>
        </div>
      </div>

      <div class="action-group">
        <button class="btn btn-primary" onclick="pingTest()">
          <svg style="width:16px;height:16px;fill:currentColor" viewBox="0 0 24 24"><path d="M12 2C6.48 2 2 6.48 2 12s4.48 10 10 10 10-4.48 10-10S17.52 2 12 2zm1 15h-2v-6h2v6zm0-8h-2V7h2v2z"/></svg>
          WS Latency: <span id="ping-val">-- ms</span>
        </button>
        <button class="btn btn-danger" onclick="confirmReboot()">
          <svg style="width:16px;height:16px;fill:currentColor" viewBox="0 0 24 24"><path d="M17.65 6.35C16.2 4.9 14.21 4 12 4c-4.42 0-7.99 3.58-7.99 8s3.57 8 7.99 8c3.73 0 6.84-2.55 7.73-6h-2.08c-.82 2.33-3.04 4-5.65 4-3.31 0-6-2.69-6-6s2.69-6 6-6c1.66 0 3.14.69 4.22 1.78L13 11h7V4l-2.35 2.35z"/></svg>
          Reboot
        </button>
      </div>
    </section>

    <!-- Dynamic Telemetry Grid -->
    <section class="grid">
      <!-- Uptime -->
      <div class="card">
        <div class="card-header">
          <svg viewBox="0 0 24 24"><path d="M11.99 2C6.47 2 2 6.48 2 12s4.47 10 9.99 10C17.52 22 22 17.52 22 12S17.52 2 11.99 2zM12 20c-4.42 0-8-3.58-8-8s3.58-8 8-8 8 3.58 8 8-3.58 8-8 8zm.5-13H11v6l5.25 3.15.75-1.23-4.5-2.67z"/></svg>
          <span>System Uptime</span>
        </div>
        <div class="card-value" id="uptime-val">00:00:00</div>
        <div class="card-sub">Realtime ticker</div>
      </div>

      <!-- Free Heap RAM -->
      <div class="card">
        <div class="card-header">
          <svg viewBox="0 0 24 24"><path d="M15 9H9v6h6V9zm-2 4h-2v-2h2v2zm8-2V9h-2V7c0-1.1-.9-2-2-2h-2V3h-2v2h-2V3H9v2H7c-1.1 0-2 .9-2 2v2H3v2h2v2H3v2h2v2c0 1.1.9 2 2 2h2v2h2v-2h2v2h2v-2h2c1.1 0 2-.9 2-2v-2h2v-2h-2v-2h2zm-4 6H7V7h10v10z"/></svg>
          <span>Free Heap</span>
        </div>
        <div class="card-value" id="heap-val">-- KB</div>
        <div class="progress-bar-bg">
          <div class="progress-bar-fill" id="heap-bar"></div>
        </div>
      </div>

      <!-- Chip Info -->
      <div class="card">
        <div class="card-header">
          <svg viewBox="0 0 24 24"><path d="M4 6h16v12H4z" fill="none"/><path d="M20 4H4c-1.1 0-2 .9-2 2v12c0 1.1.9 2 2 2h16c1.1 0 2-.9 2-2V6c0-1.1-.9-2-2-2zm0 14H4V6h16v12z"/></svg>
          <span>Architecture</span>
        </div>
        <div class="card-value">ESP32-C3</div>
        <div class="card-sub">RISC-V @ 160 MHz</div>
      </div>

      <!-- WiFi Info -->
      <div class="card">
        <div class="card-header">
          <svg viewBox="0 0 24 24"><path d="M12 3C6.95 3 2.39 5.25 0 8.87l2.83 2.83C4.5 9.1 8.04 7.5 12 7.5s7.5 1.6 9.17 4.2L24 8.87C21.61 5.25 17.05 3 12 3zm0 6c-3.13 0-5.96 1.4-7.9 3.63l2.83 2.83C8.25 14.15 10 13.5 12 13.5s3.75.65 5.07 1.96l2.83-2.83C17.96 10.4 15.13 9 12 9zm0 6c-1.22 0-2.32.55-3.08 1.42L12 19.5l3.08-3.08C14.32 15.55 13.22 15 12 15z"/></svg>
          <span>WS Port</span>
        </div>
        <div class="card-value">Port 81</div>
        <div class="card-sub" id="clients-val">Clients: --</div>
      </div>
    </section>

    <!-- Footer -->
    <footer class="footer">
      <p>Powered by ESP32-C3 &bull; WebSockets Realtime Engine</p>
    </footer>
  </div>

  <script>
    const TOTAL_HEAP_ESTIMATE = 327680;
    let ws = null;
    let pingStartTime = 0;

    function formatUptime(seconds) {
      const hrs = Math.floor(seconds / 3600);
      const mins = Math.floor((seconds % 3600) / 60);
      const secs = seconds % 60;
      return [hrs, mins, secs].map(v => v.toString().padStart(2, '0')).join(':');
    }

    function initWebSocket() {
      const host = window.location.hostname || '192.168.4.1';
      const wsUrl = `ws://${host}:81/`;
      
      console.log('Connecting to WebSocket:', wsUrl);
      ws = new WebSocket(wsUrl);

      ws.onopen = () => {
        console.log('WebSocket Connection Established');
        document.getElementById('ws-status-text').innerText = 'WS Live';
        document.getElementById('ws-status-badge').className = 'status-badge ws-connected';
      };

      function updateButtonUI(isPressed) {
        const btnBadge = document.getElementById('btn-badge');
        const btnText = document.getElementById('btn-status-text');
        const btnDesc = document.getElementById('btn-desc');
        const btnDot = document.getElementById('btn-dot');
        if (isPressed) {
          btnBadge.className = 'status-badge ws-connected';
          btnText.innerText = 'PRESSED';
          btnDesc.innerText = 'BOOT Button: Pressed';
          if (btnDot) btnDot.style.backgroundColor = 'var(--success)';
        } else {
          btnBadge.className = 'status-badge';
          btnBadge.style.background = 'rgba(255, 255, 255, 0.08)';
          btnBadge.style.border = '1px solid rgba(255, 255, 255, 0.15)';
          btnBadge.style.color = 'var(--text-muted)';
          btnText.innerText = 'RELEASED';
          btnDesc.innerText = 'BOOT Button: Released';
          if (btnDot) btnDot.style.backgroundColor = 'var(--text-muted)';
        }
      }

      ws.onmessage = (event) => {
        try {
          const data = JSON.parse(event.data);
          
          if (data.type === 'telemetry') {
            document.getElementById('uptime-val').innerText = formatUptime(data.uptime || 0);
            
            if (data.free_heap !== undefined) {
              const freeKb = (data.free_heap / 1024).toFixed(1);
              document.getElementById('heap-val').innerText = freeKb + ' KB';
              const pct = Math.min(100, Math.max(5, Math.round((data.free_heap / TOTAL_HEAP_ESTIMATE) * 100)));
              document.getElementById('heap-bar').style.width = pct + '%';
            }

            if (data.led !== undefined) {
              const toggleEl = document.getElementById('led-toggle');
              toggleEl.checked = Boolean(data.led);
              document.getElementById('led-desc').innerText = data.led ? 'LED ON' : 'LED OFF';
            }

            if (data.button !== undefined) {
              updateButtonUI(Boolean(data.button));
            }

            if (data.clients !== undefined) {
              document.getElementById('clients-val').innerText = 'Clients: ' + data.clients;
            }
          } else if (data.type === 'btn') {
            if (data.state !== undefined) {
              updateButtonUI(Boolean(data.state));
            }
          } else if (data.type === 'pong') {
            const rtt = Math.round(performance.now() - pingStartTime);
            document.getElementById('ping-val').innerText = rtt + ' ms';
          }
        } catch (e) {
          console.error('Failed to parse WS payload:', e);
        }
      };

      ws.onerror = (err) => {
        console.error('WebSocket error:', err);
      };

      ws.onclose = () => {
        console.warn('WebSocket connection closed. Reconnecting in 1s...');
        document.getElementById('ws-status-text').innerText = 'Reconnecting...';
        document.getElementById('ws-status-badge').className = 'status-badge ws-disconnected';
        setTimeout(initWebSocket, 1000);
      };
    }

    function toggleLED(state) {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ action: 'toggle_led', state: state }));
      }
    }

    function pingTest() {
      if (ws && ws.readyState === WebSocket.OPEN) {
        document.getElementById('ping-val').innerText = '...';
        pingStartTime = performance.now();
        ws.send(JSON.stringify({ action: 'ping' }));
      }
    }

    function confirmReboot() {
      if (confirm('Reboot ESP32-C3 SuperMini now?')) {
        if (ws && ws.readyState === WebSocket.OPEN) {
          ws.send(JSON.stringify({ action: 'reboot' }));
        }
        alert('Reboot signal sent!');
      }
    }

    // Connect WebSocket on load
    window.addEventListener('DOMContentLoaded', initWebSocket);
  </script>
</body>
</html>
)rawliteral";

#endif // WELCOME_PAGE_H
