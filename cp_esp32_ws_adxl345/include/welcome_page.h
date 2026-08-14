#ifndef WELCOME_PAGE_H
#define WELCOME_PAGE_H

#include <Arduino.h>

const char WELCOME_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32-C3 ADXL345 3D Motion Hub</title>
  <style>
    :root {
      --bg-dark: #070a12;
      --card-bg: rgba(18, 26, 43, 0.75);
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
      --axis-x: #ff4757;
      --axis-y: #2ed573;
      --axis-z: #1e90ff;
    }

    html {
      overflow-y: auto;
      scrollbar-gutter: stable;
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
      min-height: 100dvh;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: flex-start;
      padding: 1.25rem 0.85rem;
      position: relative;
      overflow-x: hidden;
    }

    /* Ambient Glowing Background Orbs */
    body::before, body::after {
      content: '';
      position: absolute;
      border-radius: 50%;
      filter: blur(100px);
      z-index: -1;
      pointer-events: none;
    }
    body::before {
      width: 320px;
      height: 320px;
      background: radial-gradient(circle, rgba(0,242,254,0.18) 0%, rgba(79,172,254,0.04) 70%);
      top: -40px;
      left: -60px;
    }
    body::after {
      width: 350px;
      height: 350px;
      background: radial-gradient(circle, rgba(127,0,255,0.15) 0%, rgba(0,242,254,0.03) 70%);
      bottom: -60px;
      right: -60px;
    }

    .container {
      width: 100%;
      max-width: 480px;
      display: flex;
      flex-direction: column;
      gap: 1.1rem;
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
      justify-content: center;
      gap: 0.4rem;
      padding: 0.35rem 0.7rem;
      border-radius: 20px;
      font-size: 0.75rem;
      font-weight: 600;
      white-space: nowrap;
      background: rgba(255, 255, 255, 0.08);
      border: 1px solid rgba(255, 255, 255, 0.15);
      color: var(--text-muted);
      transition: background-color 0.3s ease, border-color 0.3s ease, color 0.3s ease;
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

    /* 3D Viewport Card */
    .card-3d {
      background: var(--card-bg);
      backdrop-filter: blur(20px);
      -webkit-backdrop-filter: blur(20px);
      border: 1px solid var(--card-border);
      border-radius: 20px;
      padding: 1.25rem;
      display: flex;
      flex-direction: column;
      gap: 1rem;
      position: relative;
      overflow: hidden;
    }
    .card-3d::after {
      content: '';
      position: absolute;
      top: 0; left: 0; right: 0; height: 2px;
      background: linear-gradient(90deg, transparent, var(--primary), transparent);
    }

    .card-header-bar {
      display: flex;
      align-items: center;
      justify-content: space-between;
    }
    .card-title {
      font-size: 0.95rem;
      font-weight: 700;
      color: #fff;
      display: flex;
      align-items: center;
      gap: 0.5rem;
    }

    .viewport-container {
      width: 100%;
      height: 230px;
      perspective: 800px;
      display: flex;
      align-items: center;
      justify-content: center;
      position: relative;
      background: radial-gradient(circle at center, rgba(15, 23, 42, 0.8) 0%, rgba(5, 8, 16, 0.95) 100%);
      border-radius: 14px;
      border: 1px solid rgba(255, 255, 255, 0.06);
      overflow: hidden;
      contain: layout paint;
    }

    /* Floating 3D Board Surface */
    .plane-3d-wrapper {
      width: 170px;
      height: 120px;
      position: relative;
      transform-style: preserve-3d;
      will-change: transform;
      transition: transform 0.05s ease-out;
    }

    .plane-3d {
      width: 100%;
      height: 100%;
      background: linear-gradient(135deg, rgba(13, 27, 42, 0.95) 0%, rgba(27, 38, 59, 0.9) 100%);
      border: 2px solid var(--primary);
      border-radius: 12px;
      box-shadow: 0 0 20px var(--primary-glow), inset 0 0 15px rgba(0, 242, 254, 0.15);
      position: absolute;
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      padding: 8px;
      transform-style: preserve-3d;
    }

    /* Grid overlay on 3D board */
    .plane-grid {
      position: absolute;
      inset: 4px;
      border-radius: 8px;
      background-image: 
        linear-gradient(rgba(0, 242, 254, 0.12) 1px, transparent 1px),
        linear-gradient(90deg, rgba(0, 242, 254, 0.12) 1px, transparent 1px);
      background-size: 16px 16px;
      pointer-events: none;
    }

    /* Chip Graphics */
    .esp-chip {
      width: 42px;
      height: 42px;
      background: linear-gradient(135deg, #1f2937, #111827);
      border: 1px solid rgba(0, 242, 254, 0.6);
      border-radius: 6px;
      display: flex;
      align-items: center;
      justify-content: center;
      color: var(--primary);
      font-size: 0.6rem;
      font-weight: 800;
      letter-spacing: 0.5px;
      box-shadow: 0 0 10px rgba(0, 242, 254, 0.3);
      z-index: 2;
    }
    .adxl-chip {
      position: absolute;
      bottom: 8px;
      right: 12px;
      width: 20px;
      height: 20px;
      background: #10b981;
      border-radius: 4px;
      display: flex;
      align-items: center;
      justify-content: center;
      font-size: 0.5rem;
      font-weight: 700;
      color: #000;
      box-shadow: 0 0 8px var(--success-glow);
    }

    /* 3D Axis Vectors */
    .axis {
      position: absolute;
      height: 2px;
      transform-origin: left center;
      font-size: 0.65rem;
      font-weight: 800;
      pointer-events: none;
    }
    .axis-x {
      width: 75px;
      background: var(--axis-x);
      left: 50%; top: 50%;
      box-shadow: 0 0 6px var(--axis-x);
    }
    .axis-x::after { content: 'X'; position: absolute; right: -12px; top: -6px; color: var(--axis-x); }

    .axis-y {
      width: 55px;
      background: var(--axis-y);
      left: 50%; top: 50%;
      transform: rotate(-90deg);
      box-shadow: 0 0 6px var(--axis-y);
    }
    .axis-y::after { content: 'Y'; position: absolute; right: -12px; top: -6px; color: var(--axis-y); }

    /* Dynamic Shadow */
    .plane-shadow {
      position: absolute;
      width: 160px;
      height: 110px;
      background: rgba(0, 0, 0, 0.7);
      border-radius: 16px;
      filter: blur(14px);
      transform: translateY(65px) rotateX(90deg);
      will-change: transform;
      transition: transform 0.05s ease-out;
      pointer-events: none;
    }

    /* Primary Angles Banner */
    .angles-row {
      display: grid;
      grid-template-columns: repeat(2, 1fr);
      gap: 0.75rem;
    }
    .angle-box {
      background: rgba(0, 0, 0, 0.35);
      border: 1px solid rgba(255, 255, 255, 0.08);
      border-radius: 12px;
      padding: 0.75rem;
      text-align: center;
    }
    .angle-label {
      font-size: 0.7rem;
      color: var(--text-muted);
      text-transform: uppercase;
      letter-spacing: 0.05em;
      margin-bottom: 0.2rem;
    }
    .angle-val {
      font-size: 1.4rem;
      font-weight: 800;
      color: var(--primary);
      font-family: monospace;
    }

    /* Grid Layout for Telemetry */
    .grid {
      display: grid;
      grid-template-columns: repeat(3, 1fr);
      gap: 0.75rem;
    }

    .card {
      background: var(--card-bg);
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      border: 1px solid var(--card-border);
      border-radius: 16px;
      padding: 0.85rem;
      display: flex;
      flex-direction: column;
      gap: 0.4rem;
      transition: transform 0.2s ease, border-color 0.2s ease;
    }
    .card:hover {
      border-color: rgba(255, 255, 255, 0.18);
      transform: translateY(-2px);
    }

    .card-header {
      display: flex;
      align-items: center;
      gap: 0.4rem;
      color: var(--text-muted);
      font-size: 0.7rem;
      font-weight: 600;
      text-transform: uppercase;
      letter-spacing: 0.05em;
    }
    .card-header svg {
      width: 14px;
      height: 14px;
      fill: var(--primary);
    }

    .card-value {
      font-size: 1.15rem;
      font-weight: 700;
      color: #fff;
      font-family: monospace;
    }
    .card-sub {
      font-size: 0.7rem;
      color: var(--text-muted);
    }

    /* Mini Progress Bar for Accelerometer G-force */
    .gauge-bg {
      width: 100%;
      height: 5px;
      background: rgba(255, 255, 255, 0.1);
      border-radius: 3px;
      overflow: hidden;
      margin-top: 0.2rem;
      position: relative;
    }
    .gauge-fill {
      height: 100%;
      width: 50%;
      background: linear-gradient(90deg, var(--primary), var(--accent));
      border-radius: 3px;
      transition: width 0.1s ease;
    }

    /* Controls Card */
    .control-card {
      background: var(--card-bg);
      backdrop-filter: blur(16px);
      -webkit-backdrop-filter: blur(16px);
      border: 1px solid var(--card-border);
      border-radius: 16px;
      padding: 1.1rem;
      display: flex;
      flex-direction: column;
      gap: 0.85rem;
    }

    .control-row {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding-bottom: 0.6rem;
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
      font-size: 0.85rem;
      font-weight: 600;
      color: #fff;
    }
    .control-desc {
      font-size: 0.72rem;
      color: var(--text-muted);
    }

    /* Switch */
    .switch {
      position: relative;
      display: inline-block;
      width: 46px;
      height: 24px;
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
      border-radius: 24px;
      border: 1px solid rgba(255, 255, 255, 0.1);
    }
    .slider:before {
      position: absolute;
      content: "";
      height: 16px;
      width: 16px;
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
      transform: translateX(22px);
    }

    /* Buttons */
    .btn {
      display: inline-flex;
      align-items: center;
      justify-content: center;
      gap: 0.4rem;
      padding: 0.55rem 1rem;
      border-radius: 12px;
      font-size: 0.8rem;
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
    .btn-secondary {
      background: rgba(255, 255, 255, 0.08);
      color: #fff;
      border: 1px solid rgba(255, 255, 255, 0.15);
    }
    .btn-secondary:hover {
      background: rgba(255, 255, 255, 0.15);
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
      gap: 0.6rem;
    }
    .action-group .btn {
      flex: 1;
    }

    .footer {
      text-align: center;
      font-size: 0.72rem;
      color: var(--text-muted);
      margin-top: 0.4rem;
    }

    @media (max-width: 400px) {
      .grid {
        grid-template-columns: repeat(3, 1fr);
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
          <p>ADXL345 3D Motion Hub</p>
        </div>
      </div>
      <div class="status-badge ws-disconnected" id="ws-status-badge">
        <span class="pulse-dot"></span>
        <span id="ws-status-text">Connecting...</span>
      </div>
    </header>

    <!-- 3D Plane Card -->
    <section class="card-3d">
      <div class="card-header-bar">
        <div class="card-title">
          <svg style="width:18px;height:18px;fill:var(--primary)" viewBox="0 0 24 24"><path d="M12 2C6.48 2 2 6.48 2 12s4.48 10 10 10 10-4.48 10-10S17.52 2 12 2zm-1 17.93c-3.95-.49-7-3.85-7-7.93 0-.62.08-1.21.21-1.79L9 15v1c0 1.1.9 2 2 2v1.93zm6.9-2.54c-.26-.81-1-1.39-1.9-1.39h-1v-3c0-.55-.45-1-1-1H8v-2h2c.55 0 1-.45 1-1V7h2c1.1 0 2-.9 2-2v-.41c2.93 1.19 5 4.06 5 7.41 0 2.08-.8 3.97-2.1 5.39z"/></svg>
          Floating 3D Plane
        </div>
        <div class="status-badge" id="adxl-badge">
          <span id="adxl-status-text">ADXL345: Live</span>
        </div>
      </div>

      <!-- 3D Viewport -->
      <div class="viewport-container">
        <div class="plane-shadow" id="plane-shadow"></div>
        <div class="plane-3d-wrapper" id="plane-wrapper">
          <div class="plane-3d">
            <div class="plane-grid"></div>
            <div class="esp-chip">C3</div>
            <div class="adxl-chip">ADXL</div>
            <div class="axis axis-x"></div>
            <div class="axis axis-y"></div>
          </div>
        </div>
      </div>

      <!-- Pitch / Roll Display -->
      <div class="angles-row">
        <div class="angle-box">
          <div class="angle-label">Pitch Angle</div>
          <div class="angle-val" id="pitch-val">0.0&deg;</div>
        </div>
        <div class="angle-box">
          <div class="angle-label">Roll Angle</div>
          <div class="angle-val" id="roll-val">0.0&deg;</div>
        </div>
      </div>

      <button class="btn btn-secondary" onclick="zeroCalibration()" style="width:100%">
        <svg style="width:16px;height:16px;fill:currentColor" viewBox="0 0 24 24"><path d="M12 4V1L8 5l4 4V6c3.31 0 6 2.69 6 6 0 1.01-.25 1.97-.7 2.8l1.46 1.46C19.54 15.03 20 13.57 20 12c0-4.42-3.58-8-8-8zm-6 8c0-1.01.25-1.97.7-2.8L5.24 7.74C4.46 8.97 4 10.43 4 12c0 4.42 3.58 8 8 8v3l4-4-4-4v3c-3.31 0-6-2.69-6-6z"/></svg>
        Zero / Tare Calibration
      </button>
    </section>

    <!-- Accelerometer G-Force Grid -->
    <section class="grid">
      <!-- Accel X -->
      <div class="card">
        <div class="card-header">
          <svg viewBox="0 0 24 24" style="fill:var(--axis-x)"><circle cx="12" cy="12" r="8"/></svg>
          <span>Accel X</span>
        </div>
        <div class="card-value" id="ax-val">0.00g</div>
        <div class="gauge-bg">
          <div class="gauge-fill" id="ax-bar" style="background:var(--axis-x)"></div>
        </div>
      </div>

      <!-- Accel Y -->
      <div class="card">
        <div class="card-header">
          <svg viewBox="0 0 24 24" style="fill:var(--axis-y)"><circle cx="12" cy="12" r="8"/></svg>
          <span>Accel Y</span>
        </div>
        <div class="card-value" id="ay-val">0.00g</div>
        <div class="gauge-bg">
          <div class="gauge-fill" id="ay-bar" style="background:var(--axis-y)"></div>
        </div>
      </div>

      <!-- Accel Z -->
      <div class="card">
        <div class="card-header">
          <svg viewBox="0 0 24 24" style="fill:var(--axis-z)"><circle cx="12" cy="12" r="8"/></svg>
          <span>Accel Z</span>
        </div>
        <div class="card-value" id="az-val">1.00g</div>
        <div class="gauge-bg">
          <div class="gauge-fill" id="az-bar" style="background:var(--axis-z)"></div>
        </div>
      </div>
    </section>

    <!-- Controls -->
    <section class="control-card">
      <div class="control-row">
        <div class="control-label">
          <span class="control-title">Blue Status LED (GPIO 8)</span>
          <span class="control-desc" id="led-desc">GPIO 8 LED &bull; OFF</span>
        </div>
        <label class="switch">
          <input type="checkbox" id="led-toggle" onchange="toggleLED(this.checked)">
          <span class="slider"></span>
        </label>
      </div>

      <div class="control-row">
        <div class="control-label">
          <span class="control-title">User Button (GPIO 1)</span>
          <span class="control-desc" id="btn-desc">GPIO 1 Button &bull; Released</span>
        </div>
        <div class="status-badge" id="btn-badge">
          <span class="pulse-dot" id="btn-dot" style="background-color: var(--text-muted);"></span>
          <span id="btn-status-text">RELEASED</span>
        </div>
      </div>

      <div class="action-group">
        <button class="btn btn-primary" onclick="pingTest()">
          <svg style="width:15px;height:15px;fill:currentColor" viewBox="0 0 24 24"><path d="M12 2C6.48 2 2 6.48 2 12s4.48 10 10 10 10-4.48 10-10S17.52 2 12 2zm1 15h-2v-6h2v6zm0-8h-2V7h2v2z"/></svg>
          Latency: <span id="ping-val">-- ms</span>
        </button>
        <button class="btn btn-danger" onclick="confirmReboot()">
          <svg style="width:15px;height:15px;fill:currentColor" viewBox="0 0 24 24"><path d="M17.65 6.35C16.2 4.9 14.21 4 12 4c-4.42 0-7.99 3.58-7.99 8s3.57 8 7.99 8c3.73 0 6.84-2.55 7.73-6h-2.08c-.82 2.33-3.04 4-5.65 4-3.31 0-6-2.69-6-6s2.69-6 6-6c1.66 0 3.14.69 4.22 1.78L13 11h7V4l-2.35 2.35z"/></svg>
          Reboot
        </button>
      </div>
    </section>

    <!-- Footer -->
    <footer class="footer">
      <p>Powered by ESP32-C3 &bull; ADXL345 I2C (GPIO 6/7) &bull; WebSocket Engine</p>
    </footer>
  </div>

  <script>
    let ws = null;
    let pingStartTime = 0;

    // Smoothed 3D Plane Orientation Variables
    let currentPitch = 0, currentRoll = 0;
    let targetPitch = 0, targetRoll = 0;

    let latestBtnState = null;
    let latestAccelData = null;

    function updateButtonUI(isPressed) {
      const btnBadge = document.getElementById('btn-badge');
      const btnText = document.getElementById('btn-status-text');
      const btnDesc = document.getElementById('btn-desc');
      const btnDot = document.getElementById('btn-dot');
      if (!btnBadge || !btnText || !btnDesc) return;

      const descText = isPressed ? 'GPIO 1 Button \u2022 Pressed' : 'GPIO 1 Button \u2022 Released';
      const statusText = isPressed ? 'PRESSED' : 'RELEASED';

      if (btnDesc.textContent !== descText) btnDesc.textContent = descText;
      if (btnText.textContent !== statusText) btnText.textContent = statusText;

      if (isPressed) {
        if (btnBadge.className !== 'status-badge ws-connected') btnBadge.className = 'status-badge ws-connected';
        if (btnDot) btnDot.style.backgroundColor = 'var(--success)';
      } else {
        if (btnBadge.className !== 'status-badge') btnBadge.className = 'status-badge';
        if (btnDot) btnDot.style.backgroundColor = 'var(--text-muted)';
      }
    }

    function render3D() {
      if (latestAccelData !== null) {
        const d = latestAccelData;
        latestAccelData = null;

        if (d.found !== false) {
          const adxlText = document.getElementById('adxl-status-text');
          if (adxlText && adxlText.textContent !== 'ADXL345: Live') {
            adxlText.textContent = 'ADXL345: Live';
          }
          const adxlBadge = document.getElementById('adxl-badge');
          if (adxlBadge && adxlBadge.className !== 'status-badge ws-connected') {
            adxlBadge.className = 'status-badge ws-connected';
          }

          targetPitch = d.pitch || 0;
          targetRoll = d.roll || 0;

          const pStr = (d.pitch || 0).toFixed(1) + '°';
          const rStr = (d.roll || 0).toFixed(1) + '°';
          const pitchEl = document.getElementById('pitch-val');
          const rollEl = document.getElementById('roll-val');
          if (pitchEl && pitchEl.textContent !== pStr) pitchEl.textContent = pStr;
          if (rollEl && rollEl.textContent !== rStr) rollEl.textContent = rStr;

          const axStr = (d.ax || 0).toFixed(2) + 'g';
          const ayStr = (d.ay || 0).toFixed(2) + 'g';
          const azStr = (d.az || 0).toFixed(2) + 'g';
          const axEl = document.getElementById('ax-val');
          const ayEl = document.getElementById('ay-val');
          const azEl = document.getElementById('az-val');
          if (axEl && axEl.textContent !== axStr) axEl.textContent = axStr;
          if (ayEl && ayEl.textContent !== ayStr) ayEl.textContent = ayStr;
          if (azEl && azEl.textContent !== azStr) azEl.textContent = azStr;

          updateGauge('ax-bar', d.ax || 0);
          updateGauge('ay-bar', d.ay || 0);
          updateGauge('az-bar', d.az || 0);
        } else {
          const adxlText = document.getElementById('adxl-status-text');
          if (adxlText && adxlText.textContent !== 'ADXL345: Offline') {
            adxlText.textContent = 'ADXL345: Offline';
          }
          const adxlBadge = document.getElementById('adxl-badge');
          if (adxlBadge && adxlBadge.className !== 'status-badge ws-disconnected') {
            adxlBadge.className = 'status-badge ws-disconnected';
          }
        }
      }

      // Exponential Moving Average (EMA) for silky 60fps movement
      currentPitch += (targetPitch - currentPitch) * 0.25;
      currentRoll += (targetRoll - currentRoll) * 0.25;

      const plane = document.getElementById('plane-wrapper');
      const shadow = document.getElementById('plane-shadow');

      if (plane) {
        plane.style.transform = `rotateX(${currentPitch.toFixed(2)}deg) rotateY(${currentRoll.toFixed(2)}deg)`;
      }

      if (shadow) {
        shadow.style.transform = `translateY(65px) rotateX(90deg) rotateZ(${(-currentRoll * 0.5).toFixed(2)}deg) scale(${(1 - Math.abs(currentPitch)/120).toFixed(2)})`;
      }

      requestAnimationFrame(render3D);
    }

    function updateGauge(id, val) {
      // Clamp -2g .. +2g to 0% .. 100%
      const pct = Math.min(100, Math.max(0, ((val + 2.0) / 4.0) * 100));
      const bar = document.getElementById(id);
      if (bar) bar.style.width = pct + '%';
    }

    function initWebSocket() {
      const host = window.location.hostname || '192.168.4.1';
      const wsUrl = `ws://${host}:81/`;
      
      console.log('Connecting to WebSocket:', wsUrl);
      ws = new WebSocket(wsUrl);

      ws.onopen = () => {
        console.log('WebSocket Connection Established');
        const wsText = document.getElementById('ws-status-text');
        if (wsText && wsText.textContent !== 'WS Live') wsText.textContent = 'WS Live';
        const wsBadge = document.getElementById('ws-status-badge');
        if (wsBadge && wsBadge.className !== 'status-badge ws-connected') wsBadge.className = 'status-badge ws-connected';
      };

      ws.onmessage = (event) => {
        try {
          const data = JSON.parse(event.data);

          if (data.type === 'accel') {
            if (data.btn !== undefined) {
              updateButtonUI(Boolean(data.btn));
            }
            latestAccelData = data;
          } else if (data.type === 'btn') {
            if (data.state !== undefined) {
              updateButtonUI(Boolean(data.state));
            }
          } else if (data.type === 'telemetry') {
            if (data.button !== undefined) {
              updateButtonUI(Boolean(data.button));
            }
            if (data.adxl_found !== undefined) {
              const text = data.adxl_found ? 'ADXL345: Live' : 'ADXL345: Offline';
              const adxlText = document.getElementById('adxl-status-text');
              if (adxlText && adxlText.textContent !== text) adxlText.textContent = text;
              const adxlBadge = document.getElementById('adxl-badge');
              if (adxlBadge) {
                const badgeClass = data.adxl_found ? 'status-badge ws-connected' : 'status-badge ws-disconnected';
                if (adxlBadge.className !== badgeClass) adxlBadge.className = badgeClass;
              }
            }

            if (data.led !== undefined) {
              const toggleEl = document.getElementById('led-toggle');
              if (toggleEl && toggleEl.checked !== Boolean(data.led)) {
                toggleEl.checked = Boolean(data.led);
              }
              const ledDesc = document.getElementById('led-desc');
              const text = data.led ? 'GPIO 8 LED \u2022 ON' : 'GPIO 8 LED \u2022 OFF';
              if (ledDesc && ledDesc.textContent !== text) {
                ledDesc.textContent = text;
              }
            }
          } else if (data.type === 'pong') {
            const rtt = Math.round(performance.now() - pingStartTime);
            const pingEl = document.getElementById('ping-val');
            const pStr = rtt + ' ms';
            if (pingEl && pingEl.textContent !== pStr) pingEl.textContent = pStr;
          } else if (data.type === 'zero_ack') {
            console.log('Zero calibration confirmed by ESP32');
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
        const wsText = document.getElementById('ws-status-text');
        if (wsText && wsText.textContent !== 'Reconnecting...') wsText.textContent = 'Reconnecting...';
        const wsBadge = document.getElementById('ws-status-badge');
        if (wsBadge && wsBadge.className !== 'status-badge ws-disconnected') wsBadge.className = 'status-badge ws-disconnected';
        setTimeout(initWebSocket, 1000);
      };
    }

    function toggleLED(state) {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ action: 'toggle_led', state: state }));
      }
    }

    function zeroCalibration() {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ action: 'zero_accel' }));
        targetPitch = 0;
        targetRoll = 0;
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

    // Initialize on load
    window.addEventListener('DOMContentLoaded', () => {
      initWebSocket();
      requestAnimationFrame(render3D);
    });
  </script>
</body>
</html>
)rawliteral";

#endif // WELCOME_PAGE_H
