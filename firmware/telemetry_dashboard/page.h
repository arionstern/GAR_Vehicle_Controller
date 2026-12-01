// The dashboard web page. Everything is included, so it needs no internet.
#pragma once

static const char PAGE[] = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>GAR Telemetry</title>
<style>
*{box-sizing:border-box}
body{margin:0;padding:16px;background:#10151c;color:#eef2f6;font:16px system-ui,sans-serif}
main{max-width:640px;margin:auto}
header{display:flex;justify-content:space-between;align-items:center}
h1{font-size:22px;margin:8px 0}
#demo{background:#ffd24a;color:#201800;padding:4px 10px;border-radius:6px;font-weight:700}
#state{margin:12px 0;padding:18px;border-radius:10px;text-align:center;font-size:28px;font-weight:700;background:#59616b}
#state.ok{background:#17733b}
#state.lost{background:#a92727}
#state.none{background:#8a5200}
.card{background:#1b232d;border-radius:10px;padding:14px;margin-bottom:12px}
.row{display:flex;justify-content:space-between}
.value{font-weight:700;font-variant-numeric:tabular-nums}
.bar{position:relative;height:18px;margin-top:10px;background:#313c49;border-radius:9px}
.bar::before{content:"";position:absolute;left:50%;top:-3px;height:24px;width:2px;background:#8b98a7}
.dot{position:absolute;top:-2px;width:22px;height:22px;margin-left:-11px;border-radius:50%;background:#5fb3ff}
.last{min-height:20px;margin-top:6px;color:#a3afbc;font-size:14px}
.two .last{min-height:40px}
.two{display:grid;grid-template-columns:1fr 1fr;gap:12px}
[hidden]{display:none}
</style>
</head>
<body>
<main>
<header><h1>GAR Telemetry</h1><span id="demo" hidden>DEMO DATA</span></header>
<div id="state" role="status">CONNECTING</div>
<div class="card"><div class="row"><span>Steering</span><span class="value" id="steering">--</span></div>
<div class="last" id="steeringLast"></div>
<div class="bar"><div class="dot" id="steeringDot" hidden></div></div></div>
<div class="card"><div class="row"><span>Throttle</span><span class="value" id="throttle">--</span></div>
<div class="last" id="throttleLast"></div>
<div class="bar"><div class="dot" id="throttleDot" hidden></div></div></div>
<div class="two">
<div class="card"><div>Signal quality</div><div class="value" id="lq">--</div><div class="last" id="lqLast"></div></div>
<div class="card"><div>Signal strength</div><div class="value" id="rssi">--</div><div class="last" id="rssiLast"></div></div>
</div>
</main>
<script>
const $ = id => document.getElementById(id);
const classes = {'REMOTE CONNECTED':'ok', 'SIGNAL LOST':'lost', 'NO DATA':'none'};

// Last good readings. For display only. Date.now() keeps counting while a phone sleeps.
let last = null;
let wasDemo = null;

function setText(id, value, unit) {
  $(id).textContent = value === null ? '--' : value + unit;
  let text = '';
  if (value === null && last) {
    const seconds = Math.max(0, Math.floor((Date.now() - last.at) / 1000));
    text = 'Last: ' + last[id] + unit + ', ' + seconds + ' s ago';
  }
  $(id + 'Last').textContent = text;
}
function setBar(id, value) {
  setText(id, value, ' µs');
  const dot = $(id + 'Dot');
  dot.hidden = value === null;
  if (value !== null) {
    dot.style.left = Math.max(0, Math.min(100, (value - 988) / 10.24)) + '%';
  }
}
function show(d) {
  if (d.state === 'REMOTE CONNECTED') last = {...d, at: Date.now()};
  if ($('state').textContent !== d.state) $('state').textContent = d.state;
  $('state').className = classes[d.state] || '';
  setBar('steering', d.steering);
  setBar('throttle', d.throttle);
  setText('lq', d.lq, '%');
  setText('rssi', d.rssi, ' dBm');
}
async function update() {
  const abort = new AbortController();
  const timer = setTimeout(() => abort.abort(), 1000);
  try {
    const r = await fetch('/data', {cache: 'no-store', signal: abort.signal});
    if (!r.ok) throw new Error('bad response');
    const d = await r.json();
    if (d.demo !== wasDemo) last = null; // never mix demo and real readings
    wasDemo = d.demo;
    $('demo').hidden = !d.demo;
    show(d);
  } catch (e) {
    show({state: 'DISCONNECTED', steering: null, throttle: null, lq: null, rssi: null});
  } finally {
    clearTimeout(timer);
    setTimeout(update, 200);
  }
}
update();
</script>
</body>
</html>
)HTML";
