#include <Arduino.h>


#ifndef PORTAL_PAGE_H
#define PORTAL_PAGE_H

// HTML page served by the captive portal
const char PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32-C3 SuperMini Portal</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif; }
    body {
      background: linear-gradient(135deg, #0f172a 0%, #1e293b 100%);
      color: #f8fafc;
      min-height: 100vh;
      display: flex;
      align-items: center;
      justify-content: center;
      padding: 20px;
    }
    .card {
      background: rgba(30, 41, 59, 0.75);
      backdrop-filter: blur(12px);
      -webkit-backdrop-filter: blur(12px);
      border: 1px solid rgba(255, 255, 255, 0.1);
      border-radius: 24px;
      padding: 32px 24px;
      width: 100%;
      max-width: 380px;
      text-align: center;
      box-shadow: 0 20px 40px rgba(0,0,0,0.4);
    }
    h1 { font-size: 1.4rem; font-weight: 700; margin-bottom: 6px; color: #f8fafc; }
    p.subtitle { color: #94a3b8; font-size: 0.85rem; margin-bottom: 24px; }
    
    .status-container {
      margin-bottom: 24px;
    }
    .status-badge {
      display: inline-flex;
      align-items: center;
      gap: 8px;
      padding: 8px 18px;
      border-radius: 9999px;
      font-size: 0.85rem;
      font-weight: 600;
      letter-spacing: 0.05em;
      text-transform: uppercase;
      transition: all 0.3s ease;
    }
    .status-badge.off {
      background: rgba(239, 68, 68, 0.15);
      color: #fca5a5;
      border: 1px solid rgba(239, 68, 68, 0.3);
    }
    .status-badge.on {
      background: rgba(34, 197, 94, 0.15);
      color: #86efac;
      border: 1px solid rgba(34, 197, 94, 0.3);
      box-shadow: 0 0 15px rgba(34, 197, 94, 0.25);
    }
    .dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
    }
    .status-badge.off .dot { background-color: #ef4444; }
    .status-badge.on .dot { background-color: #22c55e; box-shadow: 0 0 8px #22c55e; }

    /* Toggle Switch */
    .switch-container {
      display: flex;
      justify-content: center;
      align-items: center;
      margin-bottom: 28px;
    }
    .switch {
      position: relative;
      display: inline-block;
      width: 76px;
      height: 42px;
    }
    .switch input { opacity: 0; width: 0; height: 0; }
    .slider {
      position: absolute;
      cursor: pointer;
      top: 0; left: 0; right: 0; bottom: 0;
      background-color: #334155;
      transition: .3s cubic-bezier(0.4, 0, 0.2, 1);
      border-radius: 42px;
      border: 1px solid rgba(255,255,255,0.12);
    }
    .slider:before {
      position: absolute;
      content: "";
      height: 34px;
      width: 34px;
      left: 3px;
      bottom: 3px;
      background-color: #f8fafc;
      transition: .3s cubic-bezier(0.4, 0, 0.2, 1);
      border-radius: 50%;
      box-shadow: 0 2px 5px rgba(0,0,0,0.3);
    }
    input:checked + .slider {
      background-color: #3b82f6;
      box-shadow: 0 0 20px rgba(59, 130, 246, 0.4);
    }
    input:checked + .slider:before {
      transform: translateX(34px);
    }

    /* Buttons */
    .btn-group {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 12px;
    }
    .btn {
      padding: 12px;
      border-radius: 12px;
      border: none;
      font-weight: 600;
      font-size: 0.85rem;
      cursor: pointer;
      transition: all 0.2s ease;
      text-decoration: none;
      display: inline-block;
    }
    .btn-on {
      background: #22c55e;
      color: #052e16;
    }
    .btn-on:hover { background: #16a34a; }
    .btn-off {
      background: #ef4444;
      color: #450a0a;
    }
    .btn-off:hover { background: #dc2626; }

    .info {
      margin-top: 24px;
      padding-top: 16px;
      border-top: 1px solid rgba(255,255,255,0.06);
      font-size: 0.75rem;
      color: #64748b;
    }
  </style>
</head>
<body>
  <div class="card">
    <h1>ESP32-C3 SuperMini</h1>
    <p class="subtitle">Captive Portal LED Control</p>
    
    <div class="status-container">
      <div id="badge" class="status-badge %LED_CLASS%">
        <span class="dot"></span>
        <span id="statusText">GPIO8 LED: %LED_STATUS%</span>
      </div>
    </div>

    <div class="switch-container">
      <label class="switch">
        <input type="checkbox" id="ledToggle" %LED_CHECKED% onchange="toggleLed(this.checked)">
        <span class="slider"></span>
      </label>
    </div>

    <div class="btn-group">
      <a href="/led/on" class="btn btn-on" onclick="setLed(true, event)">Turn ON</a>
      <a href="/led/off" class="btn btn-off" onclick="setLed(false, event)">Turn OFF</a>
    </div>

    <div class="info">GPIO 8 Control • ESP32-C3 SuperMini</div>
  </div>

  <script>
    function updateUI(isOn) {
      const toggle = document.getElementById('ledToggle');
      const badge = document.getElementById('badge');
      const statusText = document.getElementById('statusText');
      
      toggle.checked = isOn;
      badge.className = 'status-badge ' + (isOn ? 'on' : 'off');
      statusText.textContent = 'GPIO8 LED: ' + (isOn ? 'ON' : 'OFF');
    }

    function toggleLed(checked) {
      setLed(checked, null);
    }

    function setLed(isOn, event) {
      if (event) event.preventDefault();
      fetch('/api/led/set?state=' + (isOn ? '1' : '0'))
        .then(r => r.json())
        .then(data => {
          updateUI(data.led);
        })
        .catch(err => {
          window.location.href = isOn ? '/led/on' : '/led/off';
        });
    }
  </script>
</body>
</html>
)rawliteral";

#endif // PORTAL_PAGE_H
