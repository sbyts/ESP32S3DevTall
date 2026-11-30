#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Ridy-10-Lite Core OS</title>
<style>
  :root {
    --bg: #121210;
    --card: #1e1e1b;
    --graphite: #2d2d14;
    --orange: #fc5a2c;
    --cyan: #00beff;
    --text: #f0f0ec;
    --muted: #8a8a80;
  }
  * { box-sizing: border-box; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
  body { background: var(--bg); color: var(--text); margin: 0; padding: 16px; display: flex; justify-content: center; }
  .wrap { width: 100%; max-width: 520px; display: flex; flex-direction: column; gap: 14px; }
  .header { display: flex; justify-content: space-between; align-items: center; padding: 8px 4px; }
  .header h1 { font-size: 1.2rem; margin: 0; letter-spacing: 0.5px; }
  .badge { background: var(--graphite); color: var(--cyan); padding: 4px 12px; border-radius: 99px; font-size: 0.8rem; font-weight: 600; }
  .badge.off { background: #262622; color: var(--muted); }
  .badge.warn { background: #3b1d14; color: var(--orange); }
  .card { background: var(--card); border-radius: 18px; padding: 18px; border: 1px solid #2c2c28; }
  .card-head { display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px; }
  .card h2 { margin: 0; font-size: 0.9rem; color: var(--muted); text-transform: uppercase; letter-spacing: 1px; }
  .row { display: flex; gap: 10px; align-items: center; margin-bottom: 12px; }
  .btn { flex: 1; padding: 12px; border: none; border-radius: 12px; font-weight: 600; cursor: pointer; background: #2a2a26; color: var(--text); transition: 0.2s; }
  .btn.active { background: var(--orange); color: #fff; }
  .btn.cyan.active { background: var(--cyan); color: #000; }
  .btn.power { background: #2a2a26; border: 1px solid var(--orange); color: var(--orange); font-size: 1rem; }
  .btn.power.on { background: var(--orange); color: #fff; }
  .btn-xs { background: #2a2a26; color: var(--muted); border: 1px solid #353530; border-radius: 8px; padding: 4px 10px; font-size: 0.75rem; cursor: pointer; }
  .btn-xs.warn { border-color: var(--orange); color: var(--orange); }
  .switch-row { display: flex; justify-content: space-between; align-items: center; background: #161614; padding: 10px 12px; border-radius: 12px; margin-top: 10px; }
  .switch-title { font-size: 0.85rem; font-weight: 600; }
  .switch-sub { font-size: 0.74rem; color: var(--muted); margin-top: 2px; }
  .pill { position: relative; display: inline-block; width: 44px; height: 24px; flex-shrink: 0; }
  .pill input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; cursor: pointer; inset: 0; background: #2e2e29; border-radius: 24px; transition: 0.2s; }
  .slider:before { position: absolute; content: ""; height: 18px; width: 18px; left: 3px; bottom: 3px; background: #fff; border-radius: 50%; transition: 0.2s; }
  .pill input:checked + .slider { background: var(--orange); }
  .pill input:checked + .slider:before { transform: translateX(20px); }
  .ovr-bar { display: none; justify-content: space-between; align-items: center; background: #2a1812; border: 1px solid #52281b; padding: 8px 12px; border-radius: 10px; margin-top: 10px; font-size: 0.8rem; color: var(--orange); }
  .ovr-bar.show { display: flex; }
  input[type=range] { width: 100%; accent-color: var(--orange); height: 6px; border-radius: 5px; }
  .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; font-size: 0.85rem; }
  .stat { background: #161614; padding: 10px 12px; border-radius: 10px; }
  .stat span { display: block; color: var(--muted); font-size: 0.75rem; margin-bottom: 3px; }
  .log-box { background: #121210; border: 1px solid #2a2a25; border-radius: 10px; padding: 10px; font-family: ui-monospace, SFMono-Regular, Menlo, monospace; font-size: 0.76rem; max-height: 190px; overflow-y: auto; display: flex; flex-direction: column; gap: 4px; }
  .log-line { line-height: 1.35; word-break: break-word; }
  .l-0 { color: #d8d8d0; }
  .l-1 { color: #ffb347; }
  .l-2 { color: #ff5c5c; }
  .l-ts { color: #6e6e65; margin-right: 6px; }
  .wifi-slot { display: flex; gap: 6px; margin-bottom: 8px; }
  .wifi-slot input { width: 50%; background: #161614; border: 1px solid #333; color: var(--text); padding: 8px 10px; border-radius: 8px; font-size: 0.85rem; }
  .save-btn { width: 100%; padding: 12px; border: none; border-radius: 12px; background: var(--cyan); color: #000; font-weight: 700; cursor: pointer; margin-top: 6px; }
</style>
</head>
<body>
<div class="wrap">
  <div class="header">
    <h1>💡 RIDY-10-LITE CORE</h1>
    <div class="badge" id="netBadge">Connecting...</div>
  </div>

  <div class="card">
    <div class="card-head">
      <h2>Operating Mode</h2>
      <span class="badge" id="syncBadge">STATION SYNC</span>
    </div>
    <div class="row" style="margin-bottom:0;">
      <button id="syncBtnOn" class="btn cyan" onclick="setSyncMode(true)">Climate Station</button>
      <button id="syncBtnOff" class="btn" onclick="setSyncMode(false)">Local Standalone</button>
    </div>
    <div class="switch-row">
      <div>
        <div class="switch-title">Manual Override Lock</div>
        <div class="switch-sub">Hold manual changes until room becomes empty</div>
      </div>
      <label class="pill">
        <input type="checkbox" id="ovrToggle" checked onchange="setOvrEnabled(this.checked)">
        <span class="slider"></span>
      </label>
    </div>
    <div class="ovr-bar" id="ovrBar">
      <span>🔒 OVERRIDE LOCKED (Station commands paused)</span>
      <button class="btn-xs warn" onclick="resetOverride()">Reset Lock</button>
    </div>
  </div>

  <div class="card">
    <div class="card-head"><h2>Lighting Control</h2></div>
    <div class="row">
      <button id="pwrBtn" class="btn power" onclick="togglePower()">POWER OFF</button>
    </div>
    <div class="row">
      <button id="m1" class="btn" onclick="setMode(1)">Warm 3000K</button>
      <button id="m2" class="btn cyan" onclick="setMode(2)">Cool 6000K</button>
      <button id="m3" class="btn" onclick="setMode(3)">Mix 4500K</button>
    </div>
    <div style="margin-top:14px;">
      <div style="display:flex; justify-content:space-between; font-size:0.85rem; margin-bottom:6px;">
        <span>Brightness</span><span id="briVal">80%</span>
      </div>
      <input type="range" id="briSlider" min="10" max="100" value="80" oninput="onBriInput(this.value)" onchange="sendControl()">
    </div>
  </div>

  <div class="card">
    <div class="card-head">
      <h2>Climate Station Link</h2>
      <span class="badge off" id="stLinkBadge">OFFLINE</span>
    </div>
    <div class="grid">
      <div class="stat"><span>Ambient Light (BH1750)</span><b id="stLux">—</b></div>
      <div class="stat"><span>Presence (LD2410)</span><b id="stPres">—</b></div>
      <div class="stat"><span>Room Temp / Hum</span><b id="stClim">—</b></div>
      <div class="stat"><span>Active Scene</span><b id="stScene">None</b></div>
    </div>
  </div>

  <div class="card">
    <div class="card-head"><h2>Hardware Telemetry</h2></div>
    <div class="grid">
      <div class="stat"><span>Wi-Fi / RSSI</span><b id="tWifi">—</b></div>
      <div class="stat"><span>IP Address</span><b id="tIp">—</b></div>
      <div class="stat"><span>Free / Min Heap</span><b id="tHeap">—</b></div>
      <div class="stat"><span>CPU Temp / Uptime</span><b id="tTemp">—</b></div>
      <div class="stat"><span>Touch Delta (Δ)</span><b id="tTouch">0</b></div>
      <div class="stat"><span>Local Time (NTP)</span><b id="tTime">--:--:--</b></div>
    </div>
  </div>

  <div class="card">
    <div class="card-head">
      <h2>System Ring Log (12 Entries)</h2>
      <button class="btn-xs" onclick="clearLogs()">Clear</button>
    </div>
    <div class="log-box" id="logBox">Waiting for telemetry...</div>
  </div>

  <div class="card">
    <div class="card-head"><h2>Multi-AP Roaming & Security</h2></div>
    <div id="slots"></div>
    <div class="wifi-slot" style="margin-top:10px;">
      <input type="password" id="adminPass" placeholder="New Web/OTA Password (optional)">
      <input type="text" id="otaHost" placeholder="Hostname (ridy-lamp)">
    </div>
    <button class="save-btn" onclick="saveConfig()">Save & Reboot</button>
  </div>
</div>

<script>
let state = { on: false, mode: 1, bri: 80, sync: true, ovrEnabled: true, ovrActive: false };

function renderLightUI() {
  const pwr = document.getElementById('pwrBtn');
  pwr.textContent = state.on ? 'POWER ON' : 'POWER OFF';
  pwr.className = state.on ? 'btn power on' : 'btn power';

  document.getElementById('m1').classList.toggle('active', state.on && state.mode === 1);
  document.getElementById('m2').classList.toggle('active', state.on && state.mode === 2);
  document.getElementById('m3').classList.toggle('active', state.on && state.mode === 3);

  document.getElementById('briSlider').value = state.bri;
  document.getElementById('briVal').textContent = state.bri + '%';

  document.getElementById('syncBtnOn').classList.toggle('active', state.sync);
  document.getElementById('syncBtnOff').classList.toggle('active', !state.sync);
  const sb = document.getElementById('syncBadge');
  sb.textContent = state.sync ? 'STATION SYNC' : 'LOCAL MODE';
  sb.className = state.sync ? 'badge' : 'badge off';

  document.getElementById('ovrToggle').checked = state.ovrEnabled;
  const ob = document.getElementById('ovrBar');
  ob.classList.toggle('show', state.sync && state.ovrActive);
}

function setSyncMode(enabled) {
  state.sync = enabled;
  if (!enabled) state.ovrActive = false;
  renderLightUI();
  fetch('/api/control', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({ sync: enabled })
  });
}

function setOvrEnabled(enabled) {
  state.ovrEnabled = enabled;
  if (!enabled) state.ovrActive = false;
  renderLightUI();
  fetch('/api/control', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({ ovrEnabled: enabled })
  });
}

function resetOverride() {
  state.ovrActive = false;
  renderLightUI();
  fetch('/api/control', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({ resetOverride: true })
  });
}

function togglePower() {
  state.on = !state.on;
  if (state.sync && state.ovrEnabled) state.ovrActive = true;
  renderLightUI();
  sendControl();
}

function setMode(m) {
  state.on = true;
  state.mode = m;
  if (state.sync && state.ovrEnabled) state.ovrActive = true;
  renderLightUI();
  sendControl();
}

function onBriInput(v) {
  state.bri = parseInt(v, 10);
  document.getElementById('briVal').textContent = v + '%';
}

async function sendControl() {
  if (state.sync && state.ovrEnabled) {
    state.ovrActive = true;
    renderLightUI();
  }
  await fetch('/api/control', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({ on: state.on, mode: state.mode, bri: state.bri })
  });
}

async function clearLogs() {
  await fetch('/api/logs/clear', { method: 'POST' });
  fetchTelemetry();
}

async function fetchTelemetry() {
  try {
    const r = await fetch('/api/telemetry');
    const d = await r.json();
    state.on = d.on;
    state.mode = d.mode;
    state.bri = d.bri;
    if (typeof d.sync === 'boolean') state.sync = d.sync;
    if (typeof d.ovrEnabled === 'boolean') state.ovrEnabled = d.ovrEnabled;
    if (typeof d.ovrActive === 'boolean') state.ovrActive = d.ovrActive;
    renderLightUI();

    document.getElementById('netBadge').textContent = d.apMode ? 'AP FALLBACK' : (d.ssid + ' (' + d.rssi + ' dBm)');
    document.getElementById('tWifi').textContent = d.ssid + ' (' + d.rssi + ' dBm)';
    document.getElementById('tIp').textContent = d.ip;
    document.getElementById('tHeap').textContent = Math.round(d.freeHeap/1024) + ' / ' + Math.round(d.minHeap/1024) + ' KB';
    document.getElementById('tTemp').textContent = d.temp.toFixed(1) + '°C / ' + d.uptime + 's';
    document.getElementById('tTouch').textContent = (d.touch >= 0 ? '+' : '') + d.touch;
    if (d.time) document.getElementById('tTime').textContent = d.time;

    const lb = document.getElementById('stLinkBadge');
    lb.textContent = d.stationOnline ? 'ONLINE' : 'OFFLINE';
    lb.className = d.stationOnline ? 'badge' : 'badge off';

    document.getElementById('stLux').textContent = (d.extLux >= 0) ? (d.extLux.toFixed(1) + ' lx') : '—';
    document.getElementById('stPres').textContent = d.stationOnline ? (d.extPresent ? 'Detected' : 'Empty') : '—';
    document.getElementById('stClim').textContent = (d.extTemp > -100 && d.extHum >= 0)
      ? (d.extTemp.toFixed(1) + '°C / ' + d.extHum.toFixed(0) + '%')
      : '—';
    document.getElementById('stScene').textContent = d.scene || 'None';

    if (d.logs) {
      const box = document.getElementById('logBox');
      box.innerHTML = d.logs.map(x =>
        `<div class="log-line l-${x.l}"><span class="l-ts">[${x.t}s]</span>${x.m}</div>`
      ).join('');
      box.scrollTop = box.scrollHeight;
    }
  } catch(e) {}
}

async function loadConfig() {
  const r = await fetch('/api/config');
  const d = await r.json();
  document.getElementById('otaHost').value = d.host || 'ridy-lamp';
  const container = document.getElementById('slots');
  container.innerHTML = '';
  for (let i = 0; i < 6; i++) {
    const s = d.nets[i] || {ssid:'', pass:''};
    container.innerHTML += `<div class="wifi-slot">
      <input type="text" id="ssid_${i}" value="${s.ssid}" placeholder="Slot ${i+1} SSID">
      <input type="password" id="pass_${i}" value="${s.pass}" placeholder="Password">
    </div>`;
  }
}

async function saveConfig() {
  let nets = [];
  for (let i = 0; i < 6; i++) {
    nets.push({
      ssid: document.getElementById('ssid_'+i).value.trim(),
      pass: document.getElementById('pass_'+i).value
    });
  }
  const payload = {
    nets: nets,
    pass: document.getElementById('adminPass').value,
    host: document.getElementById('otaHost').value.trim()
  };
  await fetch('/api/save', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify(payload)
  });
  alert('Saved! Device is rebooting...');
}

loadConfig();
fetchTelemetry();
setInterval(fetchTelemetry, 2000);
</script>
</body>
</html>
)rawliteral";
