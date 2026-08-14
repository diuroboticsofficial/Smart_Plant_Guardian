
#pragma once

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Plant Guardian</title>
<style>
  :root{
    --bg:#f4f8f5; --card:#ffffff; --card2:#eef4ef; --line:#d6e2d8;
    --green:#3f9142; --green2:#2f8f45; --amber:#b9790f; --red:#c8392f;
    --text:#1b2a1f; --sub:#5a6f5e;
  }
  *{box-sizing:border-box;}
  body{
    margin:0; font-family:-apple-system,Segoe UI,Roboto,Arial,sans-serif;
    background:radial-gradient(circle at top,#f7fbf7,#e7f0e8 70%);
    color:var(--text); min-height:100vh; padding:16px;
  }
  header{ text-align:center; margin-bottom:18px; }
  header h1{ margin:0; font-size:1.9rem; }
  header p{ margin:4px 0 0; color:var(--sub); font-size:.95rem; }
  .status-row{ display:flex; justify-content:center; gap:8px; margin-top:10px; flex-wrap:wrap;}
  .pill{ padding:4px 12px; border-radius:20px; font-size:.75rem; font-weight:600; border:1px solid var(--line); background:var(--card2);}
  .pill.on{ color:#0c140f; background:var(--green2); border-color:var(--green2); }
  .pill.off{ color:var(--sub); }
  .pill.auto{ color:#0c140f; background:var(--amber); border-color:var(--amber); }

  .grid{ display:grid; grid-template-columns:repeat(auto-fit,minmax(150px,1fr)); gap:12px; max-width:900px; margin:0 auto; }
  .card{ background:var(--card); border:1px solid var(--line); border-radius:16px; padding:16px; text-align:center; box-shadow:0 2px 8px rgba(27,42,31,.06); }
  .card .label{ color:var(--sub); font-size:.85rem; text-transform:uppercase; letter-spacing:.05em; }
  .card .value{ font-size:2.2rem; font-weight:700; margin-top:6px; }
  .card .unit{ font-size:1.1rem; color:var(--sub); font-weight:400; }
  .ring{ width:110px; height:110px; margin:6px auto 0; border-radius:50%;
    display:flex; align-items:center; justify-content:center; position:relative;
    background:conic-gradient(var(--ringcolor,var(--green)) calc(var(--pct,0)*1%), var(--line) 0);
  }
  .ring::before{ content:""; position:absolute; inset:9px; border-radius:50%; background:var(--card); }
  .ring span{ position:relative; font-size:1.5rem; font-weight:700; }

  section{ max-width:900px; margin:22px auto 0; }
  section h2{ font-size:1.1rem; color:var(--sub); margin:0 0 10px; font-weight:600; }

  .controlcard{ background:var(--card); border:1px solid var(--line); border-radius:16px; padding:18px; display:flex; flex-direction:column; align-items:center; gap:12px; box-shadow:0 2px 8px rgba(27,42,31,.06);}
  .btnrow{ display:flex; gap:10px; flex-wrap:wrap; justify-content:center; }
  button{
    border:none; padding:12px 22px; border-radius:12px; font-size:.95rem; font-weight:600;
    cursor:pointer; transition:transform .1s ease; color:#fff;
  }
  button:active{ transform:scale(.96); }
  #btnOn{ background:var(--green); }
  #btnOff{ background:var(--red); }
  #btnAuto{ background:var(--amber); color:#0c140f; }
  button:disabled{ opacity:.4; cursor:default; }

  .panel{ background:var(--card); border:1px solid var(--line); border-radius:16px; padding:16px; box-shadow:0 2px 8px rgba(27,42,31,.06); }
  canvas{ width:100%; height:180px; display:block; }

  table{ width:100%; border-collapse:collapse; font-size:.9rem; }
  th,td{ text-align:left; padding:6px 4px; border-bottom:1px solid var(--line); }
  th{ color:var(--sub); font-weight:600; }

  footer{ text-align:center; color:var(--sub); font-size:.8rem; margin:26px 0 6px; }
</style>
</head>
<body>

<header>
  <h1>🌱 Plant Guardian</h1>
  <p>Live sensor dashboard &middot; auto-refreshes every 2s</p>
  <div class="status-row">
    <span class="pill" id="pillConn">connecting...</span>
    <span class="pill" id="pillPump">pump: --</span>
    <span class="pill" id="pillMode">mode: --</span>
  </div>
</header>

<div class="grid">
  <div class="card">
    <div class="label">Plant Health</div>
    <div class="ring" id="ringHealth"><span id="valHealth">--%</span></div>
  </div>
  <div class="card">
    <div class="label">Soil Moisture (Water)</div>
    <div class="ring" id="ringSoil"><span id="valSoil">--%</span></div>
  </div>
  <div class="card">
    <div class="label">Temperature</div>
    <div class="value" id="valTemp">--<span class="unit">&deg;C</span></div>
  </div>
  <div class="card">
    <div class="label">Humidity</div>
    <div class="value" id="valHum">--<span class="unit">%</span></div>
  </div>
</div>

<section>
  <h2>Pump Control</h2>
  <div class="controlcard">
    <div class="btnrow">
      <button id="btnOn" onclick="pump('on')">Turn ON</button>
      <button id="btnOff" onclick="pump('off')">Turn OFF</button>
      <button id="btnAuto" onclick="setAuto()">Switch to AUTO</button>
    </div>
    <div style="font-size:.78rem;color:var(--sub);max-width:420px;">
      In <b>AUTO</b> mode the pump turns on when soil moisture drops to
      <span id="dryTh">--</span>% and off once it reaches
      <span id="wetTh">--</span>%. Pressing ON/OFF switches to
      <b>MANUAL</b> mode so you stay in control until you tap "Switch to AUTO" again.
    </div>
  </div>
</section>

<section>
  <h2>History (last 30 readings)</h2>
  <div class="panel">
    <canvas id="chart"></canvas>
    <div style="display:flex; gap:14px; justify-content:center; font-size:.75rem; margin-top:6px; color:var(--sub);">
      <span>&#9679; <span style="color:var(--green2)">Soil %</span></span>
      <span>&#9679; <span style="color:var(--amber)">Temp &deg;C</span></span>
    </div>
  </div>
</section>

<section>
  <h2>Watering Report</h2>
  <div class="panel">
    <table>
      <thead><tr><th>When</th><th>Event</th><th>Soil %</th></tr></thead>
      <tbody id="eventBody"><tr><td colspan="3">Loading...</td></tr></tbody>
    </table>
  </div>
</section>

<footer>Plant Guardian &middot; ESP32 + Soil + DHT + OLED + Relay pump</footer>

<script>
function ringColor(pct, invert){
  let p = invert ? 100-pct : pct;
  if(p >= 60) return getCss('--green2');
  if(p >= 30) return getCss('--amber');
  return getCss('--red');
}
function getCss(v){ return getComputedStyle(document.documentElement).getPropertyValue(v).trim(); }

function setRing(id, valId, pct, invert){
  const ring = document.getElementById(id);
  ring.style.setProperty('--pct', Math.max(0, Math.min(100, pct)));
  ring.style.setProperty('--ringcolor', ringColor(pct, invert));
  document.getElementById(valId).textContent = Math.round(pct) + '%';
}

async function refresh(){
  try{
    const r = await fetch('/data', {cache:'no-store'});
    const d = await r.json();
    document.getElementById('pillConn').textContent = 'online';
    document.getElementById('pillConn').className = 'pill on';

    setRing('ringHealth','valHealth', d.health, false);
    setRing('ringSoil','valSoil', d.soil, false);
    document.getElementById('valTemp').innerHTML = d.temp.toFixed(1) + '<span class="unit">&deg;C</span>';
    document.getElementById('valHum').innerHTML  = d.hum.toFixed(1) + '<span class="unit">%</span>';

    const pillPump = document.getElementById('pillPump');
    pillPump.textContent = 'pump: ' + (d.pump ? 'ON' : 'OFF');
    pillPump.className = 'pill ' + (d.pump ? 'on' : 'off');

    const pillMode = document.getElementById('pillMode');
    pillMode.textContent = 'mode: ' + d.mode.toUpperCase();
    pillMode.className = 'pill ' + (d.mode === 'auto' ? 'auto' : 'off');

    document.getElementById('dryTh').textContent = d.dryTh;
    document.getElementById('wetTh').textContent = d.wetTh;

    const manual = d.mode !== 'auto';
    document.getElementById('btnOn').disabled = manual && d.pump;
    document.getElementById('btnOff').disabled = manual && !d.pump;
  }catch(e){
    document.getElementById('pillConn').textContent = 'offline';
    document.getElementById('pillConn').className = 'pill off';
  }
}

async function pump(state){
  await fetch('/api/pump/' + state, {cache:'no-store'});
  refresh(); loadHistory(); loadEvents();
}
async function setAuto(){
  await fetch('/api/mode/auto', {cache:'no-store'});
  refresh();
}

function drawChart(points){
  const canvas = document.getElementById('chart');
  const dpr = window.devicePixelRatio || 1;
  const w = canvas.clientWidth, h = canvas.clientHeight;
  canvas.width = w*dpr; canvas.height = h*dpr;
  const ctx = canvas.getContext('2d');
  ctx.scale(dpr,dpr);
  ctx.clearRect(0,0,w,h);
  if(points.length < 2) return;

  const pad = 8;
  const plot = (arr,color,min,max)=>{
    ctx.beginPath();
    arr.forEach((v,i)=>{
      const x = pad + (i/(arr.length-1))*(w-2*pad);
      const y = h-pad - ((v-min)/(max-min||1))*(h-2*pad);
      i===0 ? ctx.moveTo(x,y) : ctx.lineTo(x,y);
    });
    ctx.strokeStyle = color; ctx.lineWidth = 2; ctx.stroke();
  };
  plot(points.map(p=>p.soil), getCss('--green2'), 0, 100);
  const temps = points.map(p=>p.temp);
  plot(temps, getCss('--amber'), Math.min(...temps)-2, Math.max(...temps)+2);
}

async function loadHistory(){
  try{
    const r = await fetch('/history', {cache:'no-store'});
    const d = await r.json();
    drawChart(d);
  }catch(e){}
}

async function loadEvents(){
  try{
    const r = await fetch('/events', {cache:'no-store'});
    const d = await r.json();
    const body = document.getElementById('eventBody');
    if(!d.length){ body.innerHTML = '<tr><td colspan="3">No events yet</td></tr>'; return; }
    body.innerHTML = d.map(e=>
      `<tr><td>${e.when}</td><td>${e.action}</td><td>${e.soil}%</td></tr>`
    ).join('');
  }catch(e){}
}

refresh(); loadHistory(); loadEvents();
setInterval(refresh, 2000);
setInterval(loadHistory, 15000);
setInterval(loadEvents, 15000);
</script>
</body>
</html>
)rawliteral";
