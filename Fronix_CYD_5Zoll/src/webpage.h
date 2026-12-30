#pragma once

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>ELS 2-Achs Werkstatt-Suite</title>
<style>
  body { font-family: Arial, sans-serif; background:#101418; color:#fff; margin:0; padding:12px; }
  h2 { color:#00e5ff; margin-top:0; margin-bottom:8px; font-size:1.1em; }
  .grid { display:grid; grid-template-columns: 1fr 1fr 1fr; gap:14px; max-width:1860px; margin:auto; align-items:stretch; }
  @media(max-width:1200px){ .grid{ grid-template-columns:1fr 1fr; } }
  @media(max-width:750px){ .grid{ grid-template-columns:1fr; } }
  .card { background:#1b222a; border:1px solid #303a46; border-radius:10px; padding:12px; display:flex; flex-direction:column; }
  .grid > div:nth-child(2) .card:last-child { flex:1; }
  .grid > div:first-child > div:last-child { margin-top:auto !important; }
  .dro { display:flex; justify-content:space-between; font-size:1.35em; font-weight:bold; margin-bottom:8px; }
  .z { color:#00e5ff; } .x { color:#ff9800; } .rpm { color:#4caf50; }
  label { display:block; font-size:0.82em; color:#aaa; margin-top:6px; }
  input, select { width:100%; padding:6px 8px; margin-top:3px; background:#0d1115; color:#fff; border:1px solid #445; border-radius:6px; box-sizing:border-box; }
  button { padding:8px 12px; border:none; border-radius:6px; font-weight:bold; cursor:pointer; margin-top:8px; }
  .btn-add { background:#0288d1; color:#fff; }
  .btn-run { background:#2e7d32; color:#fff; font-size:1.0em; width:100%; }
  .btn-thread { background:#ef6c00; color:#fff; font-size:1.0em; width:100%; }
  .btn-stop { background:#c62828; color:#fff; font-size:1.0em; width:100%; }
  .btn-del { background:#444; color:#fff; padding:4px 8px; margin:0; }
  table { width:100%; border-collapse:collapse; margin-top:8px; font-size:0.88em; }
  th, td { border-bottom:1px solid #2c3540; padding:5px; text-align:left; }
  canvas { width:100%; height:230px; background:#0d1115; border:1px solid #303a46; border-radius:8px; margin-top:8px; }
  .info-box { background:#0d1115; border:1px solid #303a46; border-radius:6px; padding:8px; margin-top:8px; font-size:0.88em; line-height:1.4; }
</style>

</head>
<body>
<div class="grid">
  <div class="card">
    <h2>Live-Status &amp; Konturvorschau</h2>
    <div class="dro">
      <span class="z" id="droZ">Z: 0.00</span>
      <span class="x" id="droX">X: 0.00</span>
      <span class="rpm" id="droRpm">0 UPM</span>
    </div>
    <div id="jobState" style="color:#ffd54f; margin-bottom:6px;">Bereit</div>
    <canvas id="cv" width="500" height="200"></canvas>
    <div style="display:flex; gap:10px; margin-top:10px;">
      <button class="btn-run" onclick="startJob()">&#9654; KONTUR STARTEN</button>
      <button class="btn-stop" onclick="stopJob()">&#9632; STOPP</button>
    </div>

    <div style="background:#0d1115; border:1px solid #303a46; border-radius:8px; padding:10px; margin-top:12px;">
      <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:6px;">
        <span style="font-weight:bold; color:#aaa; font-size:0.88em;">ACHSEN VERFAHREN &amp; NULLEN</span>
        <select id="jogStep" style="width:115px; margin-top:0; padding:4px 6px;">
          <option value="0.01">0,01 mm</option>
          <option value="0.10" selected>0,10 mm</option>
          <option value="1.00">1,00 mm</option>
          <option value="5.00">5,00 mm</option>
        </select>
      </div>

      <div style="display:grid; grid-template-columns: 1fr 1fr 1fr; gap:6px; align-items:center;">
        <button class="btn-del" style="padding:10px; background:#1e3a5f;" onclick="jogAxis('Z', -1)">&#9664; Z -</button>
        <button class="btn-add" style="margin-top:0;" onclick="jogAxis('X', -1)">&#9650; X - (Au&szlig;en)</button>
        <button class="btn-del" style="padding:10px; background:#1e3a5f;" onclick="jogAxis('Z', 1)">Z + &#9654;</button>

        <button class="btn-del" style="padding:9px; background:#263238; color:#00e5ff;" onclick="zeroAxis('Z')">Z = 0</button>
        <button class="btn-add" style="margin-top:0;" onclick="jogAxis('X', 1)">&#9660; X + (Innen)</button>
        <button class="btn-del" style="padding:9px; background:#263238; color:#ff9800;" onclick="zeroAxis('X')">X = 0</button>
      </div>

      <div style="display:flex; gap:6px; margin-top:8px;">
        <button class="btn-thread" style="margin-top:0; flex:1; padding:8px; font-size:0.9em;" onclick="zeroAxis('GOTO_Z')">&#8962; Z &rarr; 0 fahren</button>
        <button class="btn-thread" style="margin-top:0; flex:1; padding:8px; font-size:0.9em;" onclick="zeroAxis('GOTO_X')">&#8962; X &rarr; 0 fahren</button>
      </div>
    </div>
  </div>

  <div style="display:flex; flex-direction:column; gap:14px;">
    <div class="card">
      <h2>Gewindetabelle (Metrisch &amp; Zoll)</h2>
      <div style="display:flex; gap:10px;">
        <div style="flex:1">
          <label>Norm / System</label>
          <select id="thNorm" onchange="populateThreads()">
            <option value="ISO">Metrisch ISO (60&deg;)</option>
            <option value="BSW">BSW Whitworth / DIN 351 (55&deg;)</option>
            <option value="UNC">UNC Zoll-Regelgewinde (60&deg;)</option>
            <option value="UNF">UNF Zoll-Feingewinde (60&deg;)</option>
          </select>
        </div>
        <div style="flex:1">
          <label>Gewindegr&ouml;&szlig;e</label>
          <select id="thSize" onchange="selectThread()"></select>
        </div>
      </div>

      <div class="info-box" id="thInfo"></div>

      <div style="display:flex; gap:10px; margin-top:6px;">
        <div style="flex:1"><label>Steigung (mm)</label><input type="number" id="thPitch" step="0.01"></div>
        <div style="flex:1"><label>Zustellung &Oslash; (mm)</label><input type="number" id="thDepth" step="0.01"></div>
        <div style="flex:1"><label>L&auml;nge (mm)</label><input type="number" id="thLen" value="15.0" step="0.5"></div>
      </div>
      <button class="btn-thread" onclick="startThread()">&#9654; GEWINDE-ZYKLUS STARTEN</button>
    </div>

    <div class="card">
      <h2>Radien &amp; Hohlkehlen (Viertelkreis)</h2>
      <div style="display:flex; gap:10px;">
        <div style="flex:2">
          <label>Form</label>
          <select id="radType">
            <option value="0">Au&szlig;enrundung (konvex)</option>
            <option value="1">Hohlkehle (konkav am Absatz)</option>
          </select>
        </div>
        <div style="flex:1"><label>Radius R (mm)</label><input type="number" id="radVal" value="3.0" step="0.5"></div>
      </div>
      <button class="btn-add" style="width:100%;" onclick="startRadius()">&#9654; RADIUS / HOHLKEHLE STARTEN</button>
    </div>

    <div class="card">
      <h2>Abstech- &amp; Einstech-Zyklus (Spanbruch)</h2>
      <div style="display:flex; gap:10px;">
        <div style="flex:1"><label>Tiefe &Oslash; (mm)</label><input type="number" id="partDepth" value="20.0" step="0.5"></div>
        <div style="flex:1"><label>Hub &Oslash; (mm)</label><input type="number" id="partPeck" value="1.5" step="0.1"></div>
        <div style="flex:1"><label>Vorschub X</label><input type="number" id="partFeed" value="0.05" step="0.01"></div>
      </div>
      <button class="btn-stop" style="background:#d84315;" onclick="startParting()">&#9654; ABSTECH-ZYKLUS STARTEN</button>
    </div>
  </div>

  <div class="card">
    <h2>Mehrstufen-Kontur planen</h2>

    <div style="background:#0d1115; border:1px solid #303a46; border-radius:6px; padding:10px; margin-bottom:10px;">
      <div style="display:flex; gap:8px; align-items:center;">
        <input type="text" id="progName" value="Welle_01" placeholder="Programmname" style="flex:2; margin-top:0;">
        <select id="progSlot" style="flex:1; margin-top:0;">
          <option value="1">Slot 1</option>
          <option value="2">Slot 2</option>
          <option value="3">Slot 3</option>
          <option value="4">Slot 4</option>
          <option value="5">Slot 5</option>
        </select>
      </div>
      <div style="display:flex; gap:6px; margin-top:6px;">
        <button class="btn-add" style="margin-top:0; flex:1;" onclick="saveSlot()">Speichern</button>
        <button class="btn-run" style="margin-top:0; flex:1; font-size:0.9em;" onclick="loadSlot()">Laden</button>
      </div>
      <div id="saveMsg" style="color:#4caf50; font-size:0.85em; margin-top:6px;"></div>
    </div>

    <div style="display:flex; gap:8px;">
      <div style="flex:1"><label>Rohmaterial-&Oslash; (mm)</label><input type="number" id="stockDia" value="25.0" step="0.1" onchange="draw()"></div>
      <div style="flex:1"><label>Vorschub (mm/U)</label><input type="number" id="feed" value="0.10" step="0.01"></div>
      <div style="flex:1"><label>Zustellung &Oslash; (mm)</label><input type="number" id="stepX" value="0.50" step="0.05"></div>
    </div>

    <div style="display:flex; gap:8px; margin-top:10px;">
      <div style="flex:1">
        <label>Typ</label>
        <select id="sType" onchange="toggleInputs()">
          <option value="0">Zylinder</option>
          <option value="1">Kegel / Fase</option>
        </select>
      </div>
      <div style="flex:1"><label id="lblDR">&Oslash; Rechts (mm)</label><input type="number" id="dRight" value="16.0" step="0.1"></div>
      <div style="flex:1" id="boxDL" style="display:none"><label>&Oslash; Links (mm)</label><input type="number" id="dLeft" value="20.0" step="0.1"></div>
      <div style="flex:1"><label>L&auml;nge (mm)</label><input type="number" id="sLen" value="15.0" step="0.1"></div>
    </div>
    <button class="btn-add" style="width:100%;" onclick="addStep()">+ Abschnitt hinzuf&uuml;gen</button>

    <table>
      <thead><tr><th>#</th><th>Typ</th><th>&Oslash; Rechts</th><th>&Oslash; Links</th><th>L&auml;nge</th><th></th></tr></thead>
      <tbody id="stepTable"></tbody>
    </table>
  </div>
</div>

    <div style="background:#0d1115; border:1px solid #303a46; border-radius:8px; padding:10px; margin-top:auto;">
      <div style="display:flex; justify-content:space-between; align-items:center;">
        <span style="font-weight:bold; color:#00e5ff; font-size:0.9em;">G-CODE LIGHT (G00 / G01 / G28)</span>
        <span id="gcLineInfo" style="color:#ffd54f; font-size:0.82em;">Bereit</span>
      </div>
      <textarea id="gcodeBox" rows="6" style="width:100%; margin-top:6px; background:#141a21; color:#a5d6a7; border:1px solid #445; border-radius:6px; padding:6px; font-family:monospace; font-size:0.88em; box-sizing:border-box;">(Beispiel: Fase + Absatz)
G00 Z0 X1.0
G01 Z-2.0 X3.0 F0.10
G01 Z-15.0 F0.10
G00 X0
G28</textarea>
      <div style="display:flex; gap:8px; margin-top:6px;">
        <button class="btn-run" style="margin-top:0;" onclick="runGcode()">&#9654; G-CODE STARTEN</button>
        <button class="btn-stop" style="margin-top:0;" onclick="stopGcode()">&#9632; STOPP</button>
      </div>
    </div>




<script>
let curThreads = "";
let stepData = "1,10,12,2|0,12,12,18|1,12,20,15|0,20,20,15";
let liveZ = 0.0;
let liveX = 0.0;
let gcRunning = false;
let lastGearMove = 0;

function render(){
  const tb = document.getElementById('stepTable');
  tb.innerHTML = '';
  const list = stepData ? stepData.split('|') : ''.split('|');
  for(let i = 0; i < list.length; i++){
    if(!list.at(i)) continue;
    const c = list.at(i).split(',');
    const tp = parseInt(c.at(0));
    const dr = parseFloat(c.at(1));
    const dl = parseFloat(c.at(2));
    const ln = parseFloat(c.at(3));

    const selType = '<select style="padding:3px; margin:0; font-size:0.9em;" onchange="updateStep(' + i + ', 0, this.value)">' +
                    '<option value="0"' + (tp===0?' selected':'') + '>Zyl</option>' +
                    '<option value="1"' + (tp===1?' selected':'') + '>Kegel</option></select>';

    const inDR = '<input type="number" step="0.1" value="' + dr.toFixed(1) + '" style="padding:3px; margin:0; width:56px;" onchange="updateStep(' + i + ', 1, this.value)">';
    const inDL = (tp === 0)
      ? '<span style="color:#666;">-</span>'
      : '<input type="number" step="0.1" value="' + dl.toFixed(1) + '" style="padding:3px; margin:0; width:56px;" onchange="updateStep(' + i + ', 2, this.value)">';
    const inLN = '<input type="number" step="0.1" value="' + ln.toFixed(1) + '" style="padding:3px; margin:0; width:56px;" onchange="updateStep(' + i + ', 3, this.value)">';

    tb.innerHTML += '<tr><td>' + (i+1) + '</td><td>' + selType + '</td><td>' + inDR + '</td><td>' + inDL + '</td><td>' + inLN + '</td><td><button class="btn-del" onclick="delStep(' + i + ')">X</button></td></tr>';
  }
  draw();
}

function updateStep(idx, field, val){
  const list = stepData.split('|');
  if(!list.at(idx)) return;
  const c = list.at(idx).split(',');
  let tp = parseInt(c.at(0));
  let dr = parseFloat(c.at(1));
  let dl = parseFloat(c.at(2));
  let ln = parseFloat(c.at(3));

  const num = parseFloat(val);
  if(field === 0){
    tp = parseInt(val);
    if(tp === 0) dl = dr;
  } else if(field === 1 && !isNaN(num)){
    dr = num;
    if(tp === 0) dl = dr;
  } else if(field === 2 && !isNaN(num)){
    dl = num;
  } else if(field === 3 && !isNaN(num) && num > 0){
    ln = num;
  }

  let next = '';
  for(let i = 0; i < list.length; i++){
    if(!list.at(i)) continue;
    const item = (i === idx) ? (tp + ',' + dr + ',' + dl + ',' + ln) : list.at(i);
    next = next ? (next + '|' + item) : item;
  }
  stepData = next;
  render();
}

function stopGcode(){
  gcRunning = false;
  document.getElementById('gcLineInfo').innerText = 'Gestoppt';
  fetch('/stop');
}

async function runGcode(){
  if(gcRunning) return;
  const rawLines = document.getElementById('gcodeBox').value.split('\n');
  gcRunning = true;
  let curFeed = parseFloat(document.getElementById('feed').value) || 0.10;

  for(let i = 0; i < rawLines.length; i++){
    if(!gcRunning) break;
    let line = rawLines.at(i).replace(/\(.*?\)/g, '').split(';').at(0).trim().toUpperCase();
    if(!line) continue;

    document.getElementById('gcLineInfo').innerText = 'Zeile ' + (i+1) + ': ' + line;

    if(line.indexOf('M30') !== -1 || line.indexOf('M02') !== -1) break;
    if(line.indexOf('G92') !== -1){
      await fetch('/zero?axis=ALL');
      await new Promise(function(r){ setTimeout(r, 200); });
      continue;
    }
    if(line.indexOf('G28') !== -1){
      await fetch('/zero?axis=GOTO_X');
      await new Promise(function(r){ setTimeout(r, 1200); });
      await fetch('/zero?axis=GOTO_Z');
      await new Promise(function(r){ setTimeout(r, 1500); });
      continue;
    }
    if(line.indexOf('G04') !== -1){
      const pm = line.match(/P([0-9.]+)/);
      const ms = pm ? parseFloat(pm.at(1)) : 500;
      await new Promise(function(r){ setTimeout(r, ms); });
      continue;
    }

    const isG1 = (line.indexOf('G01') !== -1 || line.indexOf('G1 ') !== -1 || line === 'G1') ? 1 : 0;
    const isG0 = (line.indexOf('G00') !== -1 || line.indexOf('G0 ') !== -1 || line === 'G0') ? 1 : 0;
    const zm = line.match(/Z([-0-9.]+)/);
    const xm = line.match(/X([-0-9.]+)/);
    const fm = line.match(/F([0-9.]+)/);

    if(fm) curFeed = parseFloat(fm.at(1));
    if(!isG1 && !isG0 && !zm && !xm) continue;

    const hz = zm ? 1 : 0;
    const zv = zm ? parseFloat(zm.at(1)) : 0;
    const hx = xm ? 1 : 0;
    const xv = xm ? parseFloat(xm.at(1)) : 0;

    await fetch('/gcode?g1=' + isG1 + '&hz=' + hz + '&z=' + zv + '&hx=' + hx + '&x=' + xv + '&f=' + curFeed);
    await new Promise(function(r){ setTimeout(r, isG1 ? 600 : 1200); });

    if(isG1){
      for(let w = 0; w < 240; w++){
        if(!gcRunning) break;
        const st = await fetch('/status').then(function(r){ return r.json(); }).catch(function(){ return {gear:0}; });
        if(st.gear === 0) break;
        await new Promise(function(r){ setTimeout(r, 250); });
      }
    }
  }
  gcRunning = false;
  document.getElementById('gcLineInfo').innerText = 'Fertig';
}


function populateThreads(){
  const norm = document.getElementById('thNorm').value;
  fetch('/threads?norm=' + norm).then(function(r){ return r.text(); }).then(function(txt){
    curThreads = txt;
    const sel = document.getElementById('thSize');
    sel.innerHTML = '';
    const lines = txt.split('\n');
    for(let i = 0; i < lines.length; i++){
      if(!lines.at(i)) continue;
      const cols = lines.at(i).split(';');
      const opt = document.createElement('option');
      opt.value = i;
      opt.text = cols.at(0);
      sel.appendChild(opt);
    }
    if(norm === 'BSW') sel.value = 3;
    selectThread();
  });
}

function selectThread(){
  const idx = parseInt(document.getElementById('thSize').value) || 0;
  const lines = curThreads.split('\n');
  if(!lines.at(idx)) return;
  const c = lines.at(idx).split(';');
  document.getElementById('thPitch').value = c.at(2);
  document.getElementById('thDepth').value = c.at(4);
  document.getElementById('thInfo').innerHTML =
    '<b>' + c.at(0) + '</b> | Au&szlig;en-&Oslash;: <b>' + c.at(1) + ' mm</b> | Kernlochbohrer: <b>' + c.at(3) + ' mm</b><br>' +
    'Steigung: <b>' + c.at(2) + ' mm</b> | Zustellung (&Oslash;): <b>-' + c.at(4) + ' mm</b>';
}

function startThread(){
  const p = document.getElementById('thPitch').value;
  const d = document.getElementById('thDepth').value;
  const l = document.getElementById('thLen').value;
  fetch('/thread?pitch=' + p + '&depth=' + d + '&len=' + l);
}

function startRadius(){
  const r = document.getElementById('radVal').value;
  const c = document.getElementById('radType').value;
  const f = document.getElementById('feed').value;
  fetch('/radius?r=' + r + '&c=' + c + '&feed=' + f);
}

function startParting(){
  const d = document.getElementById('partDepth').value;
  const p = document.getElementById('partPeck').value;
  const f = document.getElementById('partFeed').value;
  fetch('/parting?depth=' + d + '&peck=' + p + '&feed=' + f);
}

function jogAxis(axis, dir){
  const s = parseFloat(document.getElementById('jogStep').value) * dir;
  fetch('/jog?axis=' + axis + '&step=' + s.toFixed(3));
}

function zeroAxis(axis){
  fetch('/zero?axis=' + axis);
}

function toggleInputs(){
  const t = document.getElementById('sType').value;
  document.getElementById('boxDL').style.display = (t == '1') ? 'block' : 'none';
  document.getElementById('lblDR').innerHTML = (t == '1') ? '&Oslash; Rechts (mm)' : 'Ziel-&Oslash; (mm)';
}

function addStep(){
  const t = parseInt(document.getElementById('sType').value);
  const dr = parseFloat(document.getElementById('dRight').value);
  const dl = (t === 1) ? parseFloat(document.getElementById('dLeft').value) : dr;
  const l = parseFloat(document.getElementById('sLen').value);
  if(l <= 0) return;
  const item = t + ',' + dr + ',' + dl + ',' + l;
  stepData = stepData ? (stepData + '|' + item) : item;
  render();
}

function delStep(idx){
  const list = stepData.split('|');
  let next = '';
  for(let i = 0; i < list.length; i++){
    if(i === idx || !list.at(i)) continue;
    next = next ? (next + '|' + list.at(i)) : list.at(i);
  }
  stepData = next;
  render();
}

function render(){
  const tb = document.getElementById('stepTable');
  tb.innerHTML = '';
  const list = stepData ? stepData.split('|') : ''.split('|');
  for(let i = 0; i < list.length; i++){
    if(!list.at(i)) continue;
    const c = list.at(i).split(',');
    const tp = parseInt(c.at(0));
    const dr = parseFloat(c.at(1));
    const dl = parseFloat(c.at(2));
    const ln = parseFloat(c.at(3));

    const selType = '<select style="padding:3px; margin:0; font-size:0.9em;" onchange="updateStep(' + i + ', 0, this.value)">' +
                    '<option value="0"' + (tp===0?' selected':'') + '>Zyl</option>' +
                    '<option value="1"' + (tp===1?' selected':'') + '>Kegel</option></select>';

    const inDR = '<input type="number" step="0.1" value="' + dr.toFixed(1) + '" style="padding:3px; margin:0; width:52px;" onchange="updateStep(' + i + ', 1, this.value)">';
    const inDL = (tp === 0)
      ? '<span style="color:#666;">-</span>'
      : '<input type="number" step="0.1" value="' + dl.toFixed(1) + '" style="padding:3px; margin:0; width:52px;" onchange="updateStep(' + i + ', 2, this.value)">';
    const inLN = '<input type="number" step="0.1" value="' + ln.toFixed(1) + '" style="padding:3px; margin:0; width:52px;" onchange="updateStep(' + i + ', 3, this.value)">';

    const btnUp   = (i > 0) ? '<button class="btn-del" style="padding:3px 6px;" onclick="moveStep(' + i + ', -1)">&#9650;</button>' : '<span style="display:inline-block; width:22px;"></span>';
    const btnDown = (i < list.length - 1) ? '<button class="btn-del" style="padding:3px 6px;" onclick="moveStep(' + i + ', 1)">&#9660;</button>' : '<span style="display:inline-block; width:22px;"></span>';
    const btnDel  = '<button class="btn-del" style="padding:3px 6px; background:#8e2424;" onclick="delStep(' + i + ')">X</button>';

    tb.innerHTML += '<tr><td>' + (i+1) + '</td><td>' + selType + '</td><td>' + inDR + '</td><td>' + inDL + '</td><td>' + inLN + '</td><td style="white-space:nowrap;">' + btnUp + ' ' + btnDown + ' ' + btnDel + '</td></tr>';
  }
  draw();
}

function moveStep(idx, dir){
  const list = stepData.split('|');
  const target = idx + dir;
  if(target < 0 || target >= list.length) return;

  let next = '';
  for(let i = 0; i < list.length; i++){
    let item = list.at(i);
    if(i === idx) item = list.at(target);
    else if(i === target) item = list.at(idx);
    if(!item) continue;
    next = next ? (next + '|' + item) : item;
  }
  stepData = next;
  render();
}



function updateStep(idx, field, val){
  const list = stepData.split('|');
  if(!list.at(idx)) return;
  const c = list.at(idx).split(',');
  let tp = parseInt(c.at(0));
  let dr = parseFloat(c.at(1));
  let dl = parseFloat(c.at(2));
  let ln = parseFloat(c.at(3));

  const num = parseFloat(val);
  if(field === 0){
    tp = parseInt(val);
    if(tp === 0) dl = dr;
  } else if(field === 1 && !isNaN(num)){
    dr = num;
    if(tp === 0) dl = dr;
  } else if(field === 2 && !isNaN(num)){
    dl = num;
  } else if(field === 3 && !isNaN(num) && num > 0){
    ln = num;
  }

  let next = '';
  for(let i = 0; i < list.length; i++){
    if(!list.at(i)) continue;
    const item = (i === idx) ? (tp + ',' + dr + ',' + dl + ',' + ln) : list.at(i);
    next = next ? (next + '|' + item) : item;
  }
  stepData = next;
  render();
}
function draw(){
  const cv = document.getElementById('cv');
  const ctx = cv.getContext('2d');
  ctx.clearRect(0,0,cv.width,cv.height);
  const stock = parseFloat(document.getElementById('stockDia').value) || 25;
  const list = stepData ? stepData.split('|') : ''.split('|');
  let totalL = 0;
  let maxD = stock;
  for(let i = 0; i < list.length; i++){
    if(!list.at(i)) continue;
    const c = list.at(i).split(',');
    const dr = parseFloat(c.at(1));
    const dl = parseFloat(c.at(2));
    const ln = parseFloat(c.at(3));
    totalL += ln;
    if(dr > maxD) maxD = dr;
    if(dl > maxD) maxD = dl;
  }
  if(totalL <= 0) totalL = 50;

  const cy = cv.height / 2;
  const xRight = cv.width - 35;
  const scaleX = (cv.width - 80) / totalL;
  const scaleR = (cv.height * 0.40) / (maxD / 2);

  ctx.fillStyle = '#333';
  ctx.fillRect(10, cy - (maxD/2)*scaleR - 10, 20, maxD*scaleR + 20);
  ctx.strokeStyle = '#555';
  ctx.strokeRect(xRight - totalL*scaleX, cy - (stock/2)*scaleR, totalL*scaleX, stock*scaleR);

  let curX = xRight;
  ctx.fillStyle = '#3b5978';
  ctx.strokeStyle = '#00e5ff';
  ctx.lineWidth = 2;

  for(let i = 0; i < list.length; i++){
    if(!list.at(i)) continue;
    const c = list.at(i).split(',');
    const dr = parseFloat(c.at(1));
    const dl = parseFloat(c.at(2));
    const ln = parseFloat(c.at(3));
    const nextX = curX - ln * scaleX;
    const rR = (dr / 2) * scaleR;
    const rL = (dl / 2) * scaleR;
    ctx.beginPath();
    ctx.moveTo(curX, cy - rR);
    ctx.lineTo(nextX, cy - rL);
    ctx.lineTo(nextX, cy + rL);
    ctx.lineTo(curX, cy + rR);
    ctx.closePath();
    ctx.fill();
    ctx.stroke();
    curX = nextX;
  }

  ctx.strokeStyle = '#777';
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(10, cy);
  ctx.lineTo(cv.width - 10, cy);
  ctx.stroke();

  let toolPxX = xRight + (liveZ * scaleX);
  let curDia  = stock - liveX;
  let toolPxY = cy + (curDia / 2) * scaleR;

  toolPxX = Math.max(32, Math.min(cv.width - 10, toolPxX));
  toolPxY = Math.max(10, Math.min(cv.height - 10, toolPxY));

  ctx.strokeStyle = 'rgba(255, 235, 59, 0.45)';
  ctx.beginPath();
  ctx.moveTo(toolPxX - 10, toolPxY);
  ctx.lineTo(toolPxX + 10, toolPxY);
  ctx.moveTo(toolPxX, toolPxY - 10);
  ctx.lineTo(toolPxX, toolPxY + 10);
  ctx.stroke();

  ctx.fillStyle = '#ffeb3b';
  ctx.beginPath();
  ctx.moveTo(toolPxX, toolPxY);
  ctx.lineTo(toolPxX - 5, toolPxY + 13);
  ctx.lineTo(toolPxX + 5, toolPxY + 13);
  ctx.closePath();
  ctx.fill();

  ctx.fillStyle = '#ff1744';
  ctx.beginPath();
  ctx.arc(toolPxX, toolPxY, 4, 0, Math.PI * 2);
  ctx.fill();
}

function saveSlot(){
  const slot = document.getElementById('progSlot').value;
  const name = document.getElementById('progName').value || 'Kontur';
  const stock = document.getElementById('stockDia').value;
  const feed = document.getElementById('feed').value;
  localStorage.setItem('els_p_' + slot, name + '#' + stock + '#' + feed + '#' + stepData);
  updateSlotLabels();
  document.getElementById('saveMsg').innerText = 'Gespeichert in Slot ' + slot;
}

function loadSlot(){
  const slot = document.getElementById('progSlot').value;
  const raw = localStorage.getItem('els_p_' + slot);
  if(!raw){ document.getElementById('saveMsg').innerText = 'Slot leer!'; return; }
  const p = raw.split('#');
  document.getElementById('progName').value = p.at(0);
  document.getElementById('stockDia').value = p.at(1);
  document.getElementById('feed').value = p.at(2);
  stepData = p.at(3);
  render();
}

function updateSlotLabels(){
  const sel = document.getElementById('progSlot');
  for(let i = 1; i <= 5; i++){
    const raw = localStorage.getItem('els_p_' + i);
    sel.options.item(i-1).text = raw ? ('Slot ' + i + ': ' + raw.split('#').at(0)) : ('Slot ' + i + ' (leer)');
  }
}

function startJob(){
  const stock = document.getElementById('stockDia').value;
  const feed  = document.getElementById('feed').value;
  const stepx = document.getElementById('stepX').value;
  fetch('/start?stock=' + stock + '&feed=' + feed + '&stepx=' + stepx + '&steps=' + encodeURIComponent(stepData));
}

function stopJob(){ fetch('/stop'); }

setInterval(function(){
  fetch('/status').then(function(r){ return r.json(); }).then(function(d){
    liveZ = d.z;
    liveX = d.x;
    document.getElementById('droZ').innerText = 'Z: ' + d.z.toFixed(2);
    document.getElementById('droX').innerText = 'X: ' + d.x.toFixed(2);
    document.getElementById('droRpm').innerText = Math.round(d.rpm) + ' UPM';
    document.getElementById('jobState').innerText = d.job ? ('Stufe ' + d.step + '/' + d.total) : 'Bereit';
    draw();
  }).catch(function(){});
}, 300);

populateThreads();
updateSlotLabels();
render();
</script>
</body>
</html>
)rawliteral";
