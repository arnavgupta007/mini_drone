#pragma once

const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
<title>DroneController</title>
<style>
  *, *::before, *::after { box-sizing:border-box; margin:0; padding:0; }
  :root {
    --bg0:#0a0a0f; --bg1:#13131a; --bg2:#1c1c26; --bg3:#252532;
    --accent:#38bdf8; --accent2:#818cf8;
    --green:#22c55e; --red:#ef4444; --amber:#f59e0b;
    --text:#e2e8f0; --muted:#64748b; --border:#2a2a3a;
  }
  body {
    background:var(--bg0); color:var(--text);
    font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;
    min-height:100vh; padding:12px; padding-bottom:40px;
  }
  .header { display:flex; align-items:center; justify-content:space-between; margin-bottom:12px; }
  .header h1 { font-size:16px; font-weight:700; color:var(--accent); letter-spacing:2px; }
  .ws-badge {
    font-size:10px; padding:3px 10px; border-radius:20px;
    background:var(--bg2); border:1px solid var(--border);
    color:var(--muted); display:flex; align-items:center; gap:5px; transition:all .3s;
  }
  .ws-badge .dot { width:7px; height:7px; border-radius:50%; background:var(--amber); }
  .ws-badge.live { color:var(--green); border-color:#16a34a44; }
  .ws-badge.live .dot { background:var(--green); animation:pulse 1.5s infinite; }
  .ws-badge.dead { color:var(--red); border-color:#7f1d1d44; }
  .ws-badge.dead .dot { background:var(--red); }
  @keyframes pulse { 0%,100%{opacity:1} 50%{opacity:.3} }

  .arm-row { display:grid; grid-template-columns:1fr 1fr; gap:10px; margin-bottom:12px; }
  .btn-arm, .btn-disarm {
    padding:16px; border-radius:12px; border:none;
    font-size:15px; font-weight:700; letter-spacing:1px;
    cursor:pointer; transition:opacity .15s, transform .1s; touch-action:manipulation;
  }
  .btn-arm    { background:var(--green); color:#fff; }
  .btn-disarm { background:var(--red);   color:#fff; }
  .btn-arm:active,.btn-disarm:active { opacity:.8; transform:scale(.97); }
  .btn-arm:disabled    { background:#1a3a25; color:#2d6a42; cursor:not-allowed; }
  .btn-disarm:disabled { background:#3a1a1a; color:#6a2d2d; cursor:not-allowed; }

  .state-banner {
    text-align:center; padding:10px; border-radius:10px;
    font-size:13px; font-weight:600; letter-spacing:1px; margin-bottom:12px;
    background:var(--bg2); border:1px solid var(--border); color:var(--muted); transition:all .3s;
  }
  .state-banner.armed { background:#0f2a1a; border-color:#16a34a66; color:var(--green); }
  .state-banner.error { background:#2a0f0f; border-color:#ef444466; color:var(--red); }

  .telem-grid { display:grid; grid-template-columns:repeat(4,1fr); gap:8px; margin-bottom:12px; }
  .telem-card {
    background:var(--bg1); border:1px solid var(--border);
    border-radius:10px; padding:10px 6px; text-align:center;
  }
  .telem-card .lbl { font-size:9px; color:var(--muted); text-transform:uppercase; letter-spacing:.8px; margin-bottom:4px; }
  .telem-card .val { font-size:18px; font-weight:700; color:var(--accent); font-variant-numeric:tabular-nums; }
  .telem-card .unit { font-size:9px; color:var(--muted); margin-top:2px; }

  .latency-row {
    display:flex; align-items:center; gap:8px;
    background:var(--bg1); border:1px solid var(--border);
    border-radius:10px; padding:8px 14px; margin-bottom:12px;
    font-size:11px; color:var(--muted);
  }
  .latency-row .ping { color:var(--green); font-weight:700; font-variant-numeric:tabular-nums; }
  .latency-row .hz   { color:var(--accent2); font-weight:700; }
  .latency-bar-bg { flex:1; height:4px; background:var(--bg3); border-radius:2px; overflow:hidden; }
  .latency-bar-fg { height:100%; background:var(--green); border-radius:2px; width:0%; transition:width .3s; }

  .section-lbl {
    font-size:10px; color:var(--muted); text-transform:uppercase;
    letter-spacing:1.5px; margin-bottom:8px; margin-top:4px;
  }

  .throttle-wrap {
    background:var(--bg1); border:1px solid var(--border);
    border-radius:12px; padding:16px; margin-bottom:12px;
  }
  .throttle-row { display:flex; align-items:center; gap:12px; }
  .throttle-label { font-size:11px; color:var(--muted); min-width:60px; }
  input[type=range] {
    -webkit-appearance:none; flex:1; height:6px;
    border-radius:3px; background:var(--bg3); outline:none;
  }
  input[type=range]::-webkit-slider-thumb {
    -webkit-appearance:none; width:22px; height:22px;
    border-radius:50%; background:var(--accent); cursor:pointer;
    box-shadow:0 0 0 3px #38bdf822;
  }
  .throttle-val {
    font-size:18px; font-weight:700; color:var(--accent);
    min-width:44px; text-align:right; font-variant-numeric:tabular-nums;
  }

  .joystick-row { display:grid; grid-template-columns:1fr 1fr; gap:10px; margin-bottom:12px; }
  .joystick-wrap {
    background:var(--bg1); border:1px solid var(--border);
    border-radius:12px; padding:12px;
    display:flex; flex-direction:column; align-items:center; gap:8px;
  }
  .joystick-title { font-size:10px; color:var(--muted); text-transform:uppercase; letter-spacing:1px; }
  canvas.joystick { border-radius:50%; background:var(--bg2); touch-action:none; display:block; }
  .joystick-vals { font-size:10px; color:var(--muted); font-variant-numeric:tabular-nums; text-align:center; }
  .joystick-vals span { color:var(--accent2); font-weight:600; }

  .attitude-wrap {
    background:var(--bg1); border:1px solid var(--border);
    border-radius:12px; padding:12px;
    display:flex; flex-direction:column; align-items:center; gap:8px; margin-bottom:12px;
  }
  canvas.attitude { display:block; }

  .failsafe-banner {
    display:none; text-align:center; padding:12px; border-radius:10px;
    font-size:13px; font-weight:700; letter-spacing:1px; margin-bottom:12px;
    background:#2a0f0f; border:1px solid #ef444488; color:var(--red);
    animation:flash .5s infinite alternate;
  }
  .failsafe-banner.show { display:block; }
  @keyframes flash { from{opacity:1} to{opacity:.4} }

  /* Debug panel */
  .debug-panel {
    background:var(--bg1); border:1px solid var(--border);
    border-radius:10px; padding:12px; margin-bottom:12px;
    font-size:11px; font-family:monospace; color:var(--muted);
    line-height:1.8;
  }
  .debug-panel .dv { color:var(--accent2); font-weight:700; }
</style>
</head>
<body>

<div class="header">
  <h1>&#9654; DRONE CTRL</h1>
  <div class="ws-badge" id="wsBadge">
    <div class="dot"></div>
    <span id="wsLabel">Connecting...</span>
  </div>
</div>

<div class="failsafe-banner" id="failsafeBanner">
  &#9888; FAILSAFE — CONNECTION LOST — MOTORS STOPPED
</div>

<div class="arm-row">
  <button class="btn-arm"    id="btnArm"    onclick="sendArm(true)"  disabled>ARM</button>
  <button class="btn-disarm" id="btnDisarm" onclick="sendArm(false)" disabled>DISARM</button>
</div>
<div class="state-banner" id="stateBanner">Connecting to drone...</div>

<div class="latency-row">
  <span>WS Latency</span>
  <span class="ping" id="pingVal">--</span>
  <span>ms</span>
  <div class="latency-bar-bg"><div class="latency-bar-fg" id="pingBar"></div></div>
  <span class="hz" id="hzVal">-- Hz</span>
</div>

<div class="section-lbl">Live telemetry</div>
<div class="telem-grid">
  <div class="telem-card">
    <div class="lbl">Roll</div>
    <div class="val" id="tRoll">0.0</div>
    <div class="unit">deg</div>
  </div>
  <div class="telem-card">
    <div class="lbl">Pitch</div>
    <div class="val" id="tPitch">0.0</div>
    <div class="unit">deg</div>
  </div>
  <div class="telem-card">
    <div class="lbl">Yaw</div>
    <div class="val" id="tYaw">0.0</div>
    <div class="unit">deg</div>
  </div>
  <div class="telem-card">
    <div class="lbl">Temp</div>
    <div class="val" id="tTemp" style="color:var(--amber)">0.0</div>
    <div class="unit">°C</div>
  </div>
</div>

<!-- Debug panel — shows exactly what ESP32 is receiving -->
<div class="section-lbl">Control debug</div>
<div class="debug-panel">
  THR:<span class="dv" id="dThr">0</span>%
  &nbsp;|&nbsp;
  ROLL:<span class="dv" id="dRoll">0</span>
  &nbsp;|&nbsp;
  PITCH:<span class="dv" id="dPitch">0</span>
  &nbsp;|&nbsp;
  YAW:<span class="dv" id="dYaw">0</span>
  &nbsp;|&nbsp;
  PKT/s:<span class="dv" id="dPkt">0</span>
  &nbsp;|&nbsp;
  ARMED:<span class="dv" id="dArmed">NO</span>
</div>

<div class="section-lbl">Attitude</div>
<div class="attitude-wrap">
  <canvas class="attitude" id="attCanvas" width="200" height="200"></canvas>
</div>

<div class="section-lbl">Throttle</div>
<div class="throttle-wrap">
  <div class="throttle-row">
    <span class="throttle-label">THROTTLE</span>
    <input type="range" id="throttleSlider" min="0" max="100" value="0"
           oninput="onThrottleChange(this.value)" disabled>
    <span class="throttle-val" id="throttleVal">0%</span>
  </div>
</div>

<div class="section-lbl">Roll / Pitch &amp; Yaw</div>
<div class="joystick-row">
  <div class="joystick-wrap">
    <div class="joystick-title">Roll / Pitch</div>
    <canvas class="joystick" id="rpCanvas" width="140" height="140"></canvas>
    <div class="joystick-vals">R:<span id="jRoll">0</span> P:<span id="jPitch">0</span></div>
  </div>
  <div class="joystick-wrap">
    <div class="joystick-title">Yaw</div>
    <canvas class="joystick" id="yawCanvas" width="140" height="140"></canvas>
    <div class="joystick-vals">Y:<span id="jYaw">0</span></div>
  </div>
</div>

<script>
// ─────────────────────────────────────────────────────────────────
// State
// ─────────────────────────────────────────────────────────────────
const ctrl = { armed:false, throttle:0, roll:0, pitch:0, yaw:0 };
let ws          = null;
let wsReady     = false;
let pingStart   = 0;
let telemCount  = 0;
let pktCount    = 0;   // outgoing control packets per second
let keepaliveTimer = null;
let pingTimer      = null;

// ─────────────────────────────────────────────────────────────────
// WebSocket
// ─────────────────────────────────────────────────────────────────
function connectWS() {
  setWsBadge('', 'Connecting...');
  ws = new WebSocket('ws://' + location.hostname + '/ws');

  ws.onopen = () => {
    wsReady = true;
    setWsBadge('live', 'Live');
    document.getElementById('btnArm').disabled    = false;
    document.getElementById('btnDisarm').disabled = true;
    document.getElementById('stateBanner').textContent = 'DISARMED — Safe';
    document.getElementById('stateBanner').className   = 'state-banner';
    document.getElementById('failsafeBanner').classList.remove('show');

    // Start PING
    schedulePing();

    // Keepalive: send CTRL every 200 ms while armed
    // This prevents the ESP32 failsafe from triggering
    keepaliveTimer = setInterval(() => {
      if (wsReady && ctrl.armed) {
        sendCtrlNow();
      }
    }, 200);
  };

  ws.onmessage = (evt) => {
    let msg;
    try { msg = JSON.parse(evt.data); } catch { return; }

    if (msg.type === 'TELEM') {
      telemCount++;
      document.getElementById('tRoll').textContent  = msg.roll.toFixed(1);
      document.getElementById('tPitch').textContent = msg.pitch.toFixed(1);
      document.getElementById('tYaw').textContent   = msg.yaw.toFixed(1);
      document.getElementById('tTemp').textContent  = msg.temp.toFixed(1);
      // Sync armed state from ESP32's perspective
      document.getElementById('dArmed').textContent = msg.armed ? 'YES' : 'NO';
      drawAttitude(msg.roll, msg.pitch);
    }
    else if (msg.type === 'PONG') {
      const ping = Math.round(performance.now() - pingStart);
      document.getElementById('pingVal').textContent = ping;
      const pct = Math.min(ping / 50 * 100, 100);
      const bar = document.getElementById('pingBar');
      bar.style.width      = pct + '%';
      bar.style.background = ping < 10 ? '#22c55e' : ping < 30 ? '#f59e0b' : '#ef4444';
    }
    else if (msg.type === 'ACK_ARM') {
      ctrl.armed = true;
      document.getElementById('btnArm').disabled          = true;
      document.getElementById('btnDisarm').disabled       = false;
      document.getElementById('throttleSlider').disabled  = false;
      document.getElementById('stateBanner').textContent  = '⚡ ARMED — Motors active';
      document.getElementById('stateBanner').className    = 'state-banner armed';
      document.getElementById('dArmed').textContent       = 'YES';
    }
    else if (msg.type === 'ACK_DISARM') {
      ctrl.armed    = false;
      ctrl.throttle = 0;
      ctrl.roll = ctrl.pitch = ctrl.yaw = 0;
      document.getElementById('btnArm').disabled          = false;
      document.getElementById('btnDisarm').disabled       = true;
      document.getElementById('throttleSlider').disabled  = true;
      document.getElementById('throttleSlider').value     = 0;
      document.getElementById('throttleVal').textContent  = '0%';
      document.getElementById('stateBanner').textContent  = 'DISARMED — Safe';
      document.getElementById('stateBanner').className    = 'state-banner';
      document.getElementById('dArmed').textContent       = 'NO';
      updateDebug();
    }
    else if (msg.type === 'ERR') {
      document.getElementById('stateBanner').textContent = '⚠ ' + msg.msg;
      document.getElementById('stateBanner').className   = 'state-banner error';
    }
  };

  ws.onclose = () => {
    wsReady = false;
    ctrl.armed = false;
    clearInterval(keepaliveTimer);  keepaliveTimer = null;
    clearTimeout(pingTimer);        pingTimer      = null;
    setWsBadge('dead', 'Disconnected');
    document.getElementById('btnArm').disabled          = true;
    document.getElementById('btnDisarm').disabled       = true;
    document.getElementById('throttleSlider').disabled  = true;
    document.getElementById('failsafeBanner').classList.add('show');
    document.getElementById('stateBanner').textContent  = 'CONNECTION LOST';
    document.getElementById('stateBanner').className    = 'state-banner error';
    setTimeout(connectWS, 2000);
  };

  ws.onerror = () => ws.close();
}

function schedulePing() {
  pingTimer = setTimeout(() => {
    if (wsReady) {
      pingStart = performance.now();
      wsSend({type:'PING'});
      schedulePing();
    }
  }, 1000);
}

// ─────────────────────────────────────────────────────────────────
// Send helpers
// ─────────────────────────────────────────────────────────────────
function wsSend(obj) {
  if (wsReady && ws && ws.readyState === WebSocket.OPEN)
    ws.send(JSON.stringify(obj));
}

// Send control packet immediately (used by keepalive + joystick)
function sendCtrlNow() {
  wsSend({
    type: 'CTRL',
    thr:   ctrl.throttle,
    roll:  ctrl.roll,
    pitch: ctrl.pitch,
    yaw:   ctrl.yaw
  });
  pktCount++;
  updateDebug();
}

// Rate-limited send for joystick/slider events (max 20 Hz)
let ctrlTimer = null;
function sendCtrl() {
  if (ctrlTimer) return;
  ctrlTimer = setTimeout(() => {
    ctrlTimer = null;
    if (ctrl.armed) sendCtrlNow();
  }, 50);
}

function sendArm(arm) {
  if (arm && ctrl.throttle > 5) {
    document.getElementById('stateBanner').textContent = '⚠ Lower throttle to 0 before arming!';
    document.getElementById('stateBanner').className   = 'state-banner error';
    return;
  }
  wsSend({ type: arm ? 'ARM' : 'DISARM' });
}

function onThrottleChange(v) {
  ctrl.throttle = parseInt(v);
  document.getElementById('throttleVal').textContent = v + '%';
  document.getElementById('dThr').textContent = v;
  sendCtrl();
}

// ─────────────────────────────────────────────────────────────────
// Debug panel updater
// ─────────────────────────────────────────────────────────────────
function updateDebug() {
  document.getElementById('dThr').textContent   = ctrl.throttle;
  document.getElementById('dRoll').textContent  = ctrl.roll;
  document.getElementById('dPitch').textContent = ctrl.pitch;
  document.getElementById('dYaw').textContent   = ctrl.yaw;
}

// Packets-per-second counter
setInterval(() => {
  document.getElementById('dPkt').textContent = pktCount;
  pktCount = 0;
}, 1000);

// Hz counter
setInterval(() => {
  document.getElementById('hzVal').textContent = telemCount + ' Hz';
  telemCount = 0;
}, 1000);

// ─────────────────────────────────────────────────────────────────
// Joystick class
// ─────────────────────────────────────────────────────────────────
class Joystick {
  constructor(id, onlyH, cb) {
    this.c   = document.getElementById(id);
    this.ctx = this.c.getContext('2d');
    this.W   = this.c.width;   this.H = this.c.height;
    this.cx  = this.W / 2;     this.cy = this.H / 2;
    this.R   = this.W / 2 - 18;
    this.kx  = this.cx; this.ky = this.cy;
    this.active = false; this.onlyH = onlyH; this.cb = cb;

    this.c.addEventListener('touchstart',  e => this.start(e), {passive:false});
    this.c.addEventListener('touchmove',   e => this.move(e),  {passive:false});
    this.c.addEventListener('touchend',    e => this.end(e),   {passive:false});
    this.c.addEventListener('touchcancel', e => this.end(e),   {passive:false});
    this.c.addEventListener('mousedown',   e => this.start(e));
    this.c.addEventListener('mousemove',   e => this.move(e));
    this.c.addEventListener('mouseup',     e => this.end(e));
    this.c.addEventListener('mouseleave',  e => this.end(e));
    this.draw();
  }

  pos(e) {
    const r = this.c.getBoundingClientRect();
    if (e.touches) return { x:e.touches[0].clientX-r.left, y:e.touches[0].clientY-r.top };
    return { x:e.clientX-r.left, y:e.clientY-r.top };
  }

  start(e) { e.preventDefault(); this.active=true; this.move(e); }

  end(e) {
    e.preventDefault();
    this.active=false;
    this.kx=this.cx; this.ky=this.cy;
    this.cb(0, 0);
    this.draw();
  }

  move(e) {
    e.preventDefault();
    if (!this.active) return;
    const p = this.pos(e);
    let dx = p.x - this.cx;
    let dy = p.y - this.cy;
    if (this.onlyH) dy = 0;
    const d = Math.sqrt(dx*dx + dy*dy);
    if (d > this.R) { dx = dx/d*this.R; dy = dy/d*this.R; }
    this.kx = this.cx + dx;
    this.ky = this.cy + dy;
    this.cb(Math.round(dx/this.R*100), Math.round(-dy/this.R*100));
    this.draw();
  }

  draw() {
    const ctx = this.ctx, W = this.W, H = this.H;
    ctx.clearRect(0,0,W,H);
    ctx.strokeStyle='#2a2a3a'; ctx.lineWidth=1.5;
    ctx.beginPath(); ctx.arc(this.cx,this.cy,this.R,0,Math.PI*2); ctx.stroke();
    ctx.lineWidth=1;
    ctx.beginPath();
    ctx.moveTo(this.cx-this.R, this.cy); ctx.lineTo(this.cx+this.R, this.cy);
    ctx.moveTo(this.cx, this.cy-this.R); ctx.lineTo(this.cx, this.cy+this.R);
    ctx.stroke();
    ctx.strokeStyle='#38bdf844'; ctx.lineWidth=2;
    ctx.beginPath(); ctx.moveTo(this.cx,this.cy); ctx.lineTo(this.kx,this.ky); ctx.stroke();
    ctx.shadowColor='#38bdf888'; ctx.shadowBlur=12;
    ctx.fillStyle='#38bdf8';
    ctx.beginPath(); ctx.arc(this.kx,this.ky,18,0,Math.PI*2); ctx.fill();
    ctx.shadowBlur=0;
    ctx.fillStyle='#1c1c26';
    ctx.beginPath(); ctx.arc(this.cx,this.cy,4,0,Math.PI*2); ctx.fill();
  }

  setWsBadge(cls, label) {
    const b = document.getElementById('wsBadge');
    b.className = 'ws-badge ' + cls;
    document.getElementById('wsLabel').textContent = label;
  }
}

function setWsBadge(cls, label) {
  const b = document.getElementById('wsBadge');
  b.className = 'ws-badge ' + cls;
  document.getElementById('wsLabel').textContent = label;
}

new Joystick('rpCanvas', false, (x, y) => {
  ctrl.roll  = x;
  ctrl.pitch = y;
  document.getElementById('jRoll').textContent  = x;
  document.getElementById('jPitch').textContent = y;
  document.getElementById('dRoll').textContent  = x;
  document.getElementById('dPitch').textContent = y;
  sendCtrl();
});

new Joystick('yawCanvas', true, (x) => {
  ctrl.yaw = x;
  document.getElementById('jYaw').textContent = x;
  document.getElementById('dYaw').textContent = x;
  sendCtrl();
});

// ─────────────────────────────────────────────────────────────────
// Attitude indicator
// ─────────────────────────────────────────────────────────────────
function drawAttitude(roll, pitch) {
  const canvas = document.getElementById('attCanvas');
  const ctx = canvas.getContext('2d');
  const W=canvas.width, H=canvas.height, cx=W/2, cy=H/2, r=W/2-6;
  ctx.clearRect(0,0,W,H);
  ctx.save();
  ctx.beginPath(); ctx.arc(cx,cy,r,0,Math.PI*2); ctx.clip();
  const pOff = pitch * 1.2;
  const rRad = roll * Math.PI / 180;
  ctx.save();
  ctx.translate(cx,cy); ctx.rotate(rRad);
  ctx.fillStyle='#1e40af'; ctx.fillRect(-W,-H+pOff,W*2,H*2);
  ctx.fillStyle='#78350f'; ctx.fillRect(-W,pOff,W*2,H*2);
  ctx.strokeStyle='#ffffff44'; ctx.lineWidth=1.5;
  ctx.beginPath(); ctx.moveTo(-W,pOff); ctx.lineTo(W,pOff); ctx.stroke();
  ctx.restore();
  ctx.strokeStyle='#fff'; ctx.lineWidth=2.5; ctx.lineCap='round';
  ctx.beginPath(); ctx.moveTo(cx-45,cy); ctx.lineTo(cx-18,cy); ctx.stroke();
  ctx.beginPath(); ctx.moveTo(cx+18,cy); ctx.lineTo(cx+45,cy); ctx.stroke();
  ctx.fillStyle='#fff'; ctx.beginPath(); ctx.arc(cx,cy,4,0,Math.PI*2); ctx.fill();
  ctx.restore();
  ctx.strokeStyle='#2a2a3a'; ctx.lineWidth=3;
  ctx.beginPath(); ctx.arc(cx,cy,r,0,Math.PI*2); ctx.stroke();
  ctx.save();
  ctx.translate(cx,cy); ctx.rotate(rRad);
  ctx.strokeStyle='#f59e0b'; ctx.lineWidth=2;
  ctx.beginPath(); ctx.moveTo(0,-r+2); ctx.lineTo(0,-r+12); ctx.stroke();
  ctx.restore();
}
drawAttitude(0,0);

// Boot
connectWS();
</script>
</body>
</html>
)rawliteral";
