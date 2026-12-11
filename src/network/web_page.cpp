#include "web_page.h"

// Single-page dashboard served at "/". It polls /api/status once a second
// and posts button presses to /api/control.
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SondeDeck</title>
<meta name="theme-color" content="#222222">
<style>
:root{--green:#00ff66;--green-hover:#00d153;--amber:#ffc107;--red:#ff6b6b;--bg:#454545;--panel:#282828;--nav:#222;--text:#f8f9fa;--muted:#d0d0d0;--line:#5f5f5f;--rule:#666;--field:#777}
*{box-sizing:border-box}
body{margin:0;min-height:100vh;display:flex;flex-direction:column;background:var(--bg);color:var(--text);font:1rem/1.5 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,"Helvetica Neue",Arial,"Noto Sans",sans-serif}
a{color:var(--green);text-decoration:none}a:hover,a:focus{color:#fff;text-decoration:underline}
::selection{color:var(--panel);background:var(--green)}
:focus-visible{outline:3px solid var(--green);outline-offset:2px}
.container{width:100%;max-width:1140px;margin:0 auto;padding:0 15px}
nav{background:var(--nav)}
nav .container{display:flex;align-items:center;gap:.6rem;padding-top:.5rem;padding-bottom:.5rem}
nav svg{height:24px;width:auto;flex:none}
.brand{font-size:1.25rem;color:var(--text)}
.by{color:var(--muted);font-size:.875rem}
.ver{margin-left:auto;color:var(--muted);font-size:.875rem;font-variant-numeric:tabular-nums}
main{padding-bottom:3rem}
h1{font-size:2rem;font-weight:500;line-height:1.2;margin:1.5rem 0 1rem}
.status{display:grid;grid-template-columns:repeat(6,1fr);gap:.5rem;margin-bottom:1rem}
.pill{background:var(--panel);border:1px solid var(--line);border-radius:.25rem;padding:.5rem;text-align:center;font-weight:500;color:var(--muted)}
.pill.ok{color:var(--green);border-color:var(--green)}
.pill.warn{color:var(--amber);border-color:var(--amber)}
.pill.bad{color:var(--red);border-color:var(--red)}
.hero{background:var(--panel);border:1px solid var(--line);border-radius:.3rem;padding:1.5rem 2rem;margin-bottom:1rem}
.hero .state{font-size:1.75rem;font-weight:500;line-height:1.2;color:var(--green)}
.hero .sub{color:var(--muted);margin-top:.35rem;font-size:1.1rem;font-weight:300}
.grid{display:grid;grid-template-columns:repeat(2,1fr);gap:1.5rem}
.card{background:var(--panel);border:1px solid var(--line);border-radius:.25rem;display:flex;flex-direction:column}
.card h2{margin:0;padding:.75rem 1.25rem;border-bottom:1px solid var(--line);font-size:1.25rem;font-weight:500}
.body{padding:1rem 1.25rem}
.row{display:flex;justify-content:space-between;gap:1rem;padding:.45rem 0;border-top:1px solid var(--rule)}
.row:first-of-type{border-top:0}
.k{color:var(--muted)}.v{text-align:right;font-variant-numeric:tabular-nums}
.mapbtn,.controls button{display:block;width:100%;border:1px solid var(--green);border-radius:.25rem;padding:.375rem .75rem;font:inherit;text-align:center;text-decoration:none;cursor:pointer}
.controls button{background:transparent;color:var(--green)}
.controls button:hover,.controls button:focus,.controls button.pressed{background:var(--green);color:var(--panel)}
.mapbtn{margin-top:1rem;background:var(--green);color:var(--panel)}
.mapbtn:hover,.mapbtn:focus{background:var(--green-hover);border-color:var(--green-hover);color:var(--panel)}
.mapbtn.disabled{background:transparent;border-color:var(--line);color:var(--muted);pointer-events:none}
.controls{display:grid;grid-template-columns:repeat(2,1fr);gap:.5rem}
.controls select,.controls input{width:100%;border:1px solid var(--field);border-radius:.25rem;padding:.375rem .75rem;background:var(--panel);color:var(--text);font:inherit}
.controls input::placeholder{color:#c8c8c8}
.controls select:focus,.controls input:focus{outline:0;border-color:var(--green);box-shadow:0 0 0 .2rem rgba(0,255,102,.25)}
.wide{grid-column:1/-1}
.hint{color:var(--muted);font-size:.875rem;margin-top:.75rem}
.feedback{display:none;margin:0 0 1rem;background:var(--panel);border:1px solid var(--line);border-radius:.25rem;padding:.75rem 1.25rem}
.feedback.ok{display:block;color:var(--green)}
.feedback.warn{display:block;color:var(--amber)}
.feedback.bad{display:block;color:var(--red)}
footer{margin-top:auto;background:var(--nav);padding:2rem 0;text-align:center}
footer p{margin:0}footer p+p{margin-top:.5rem;color:var(--muted);font-size:.875rem}
@media(max-width:768px){.status{grid-template-columns:repeat(3,1fr)}.grid{grid-template-columns:1fr}.hero{padding:1rem 1.25rem}.by{display:none}}
</style>
</head>
<body>
<nav><div class="container">
  <svg viewBox="0 0 84 60" aria-hidden="true"><polygon points="15,1 43,1 29,59 1,59" fill="#00ff66"/><polygon points="55,1 83,1 69,59 41,59" fill="#272727" stroke="#777" stroke-width="2"/></svg>
  <span class="brand">SondeDeck</span><span class="by">by A-NET</span><span class="ver" id="version">--</span>
</div></nav>
<main class="container">
  <h1>Live Dashboard</h1>
  <div class="status">
    <div class="pill" id="gps">G--</div><div class="pill" id="sonde">S--</div><div class="pill" id="recovery">R--</div>
    <div class="pill" id="logging">SD</div><div class="pill" id="freq">F--</div><div class="pill" id="online">ONL</div>
  </div>
  <div class="hero"><div class="state" id="headline">WAITING</div><div class="sub" id="headlineSub">No status yet</div></div>
  <div class="feedback" id="feedback"></div>
  <div class="grid">
    <section class="card"><h2>Sonde</h2><div class="body" id="sondeRows"></div></section>
    <section class="card"><h2>Recovery</h2><div class="body" id="recoveryRows"></div></section>
    <section class="card"><h2>Local GPS</h2><div class="body" id="localRows"></div></section>
    <section class="card"><h2>System</h2><div class="body" id="systemRows"></div></section>
    <section class="card"><h2>Frequency</h2><div class="body"><div class="controls" id="freqControls"></div><div class="hint">Preset mode steps and scans the selected country only. Set Freq mode covers 400.0&ndash;406.0 MHz in 0.1 MHz steps.</div></div></section>
    <section class="card"><h2>Device</h2><div class="body"><div class="controls" id="deviceControls"></div></div></section>
    <section class="card wide"><h2>Wi-Fi</h2><div class="body"><div class="controls" id="wifiControls"></div><div class="hint">Changing Wi-Fi may drop this page until the device joins the new network.</div></div></section>
  </div>
</main>
<footer><div class="container">
  <p><a href="https://a-net.dev/products/sondedeck/" target="_blank" rel="noopener">SondeDeck</a> | <a href="https://github.com/aarondrew313/SondeDeck" target="_blank" rel="noopener">GitHub</a></p>
  <p>Copyright &copy; A-NET. Radio capture and decoding take priority over this dashboard.</p>
</div></footer>
<script>
let lastData=null;
let feedbackTimer=null;
function cls(el,s){el.className='pill '+s}
function row(k,v){return `<div class="row"><div class="k">${k}</div><div class="v">${v??'--'}</div></div>`}
function esc(v){return String(v??'').replace(/[&<>"']/g,m=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[m]))}
function num(v,d=1,s=''){return Number.isFinite(v)?v.toFixed(d)+s:'--'}
function dist(m){return Number.isFinite(m)?(m<1000?m.toFixed(0)+' m':(m/1000).toFixed(2)+' km'):'--'}
function age(ms){return Number.isFinite(ms)?(ms/1000).toFixed(0)+'s ago':'--'}
function setPill(id,val,state){const e=document.getElementById(id);e.textContent=val;cls(e,state||'')}
function mapsLink(lat,lon){return `https://www.google.com/maps/search/?api=1&query=${lat},${lon}`}
function showFeedback(message,state='ok'){
 const e=document.getElementById('feedback');
 if(!e)return;
 e.textContent=message;
 e.className='feedback '+state;
 if(feedbackTimer)clearTimeout(feedbackTimer);
 feedbackTimer=setTimeout(()=>{e.className='feedback';e.textContent=''},2200);
}
function commandLabel(cmd){return String(cmd||'command').replaceAll('_',' ')}
async function ctrl(cmd,params={},el=null){
 if(el&&el.classList){el.classList.add('pressed')}
 showFeedback('Sending: '+commandLabel(cmd),'warn');
 try{
  const q=new URLSearchParams({cmd,...params});
  const r=await fetch('/api/control?'+q.toString(),{method:'POST',cache:'no-store'});
  if(r.ok){showFeedback('Sent: '+commandLabel(cmd),'ok')}
  else{showFeedback('Failed: '+commandLabel(cmd),'bad')}
 }catch(e){
  showFeedback('Failed: '+commandLabel(cmd),'bad');
 }
 if(el&&el.classList){setTimeout(()=>el.classList.remove('pressed'),450)}
 setTimeout(refresh,180);
}
function countryOptions(d){return (d.frequency.countries||[]).map(c=>`<option value="${esc(c)}" ${c===d.frequency.country?'selected':''}>${esc(c)}</option>`).join('')}
function renderControls(d){
 const active=document.activeElement;
 if(active&&active.tagName==='INPUT'&&active.closest('.controls')){return}
 document.getElementById('freqControls').innerHTML=`
  <select onchange="ctrl('set_country',{country:this.value},this)">${countryOptions(d)}</select>
  <button onclick="ctrl('toggle_source',{},this)">Mode: ${esc(d.frequency.source)}</button>
  <button onclick="ctrl('prev_freq',{},this)">Z / Prev</button>
  <button onclick="ctrl('next_freq',{},this)">X / Next</button>
  <button onclick="ctrl('toggle_scan',{},this)">Scan: ${d.frequency.scan?'ON':'OFF'}</button>
  <button onclick="ctrl('${d.frequency.preset_mode?'manual_mode':'preset_mode'}',{},this)">Use ${d.frequency.preset_mode?'Set Freq':'Preset'}</button>
  <input id="manualMHz" inputmode="decimal" value="${num(d.frequency.manual_mhz,1)}" aria-label="Manual MHz">
  <button onclick="ctrl('set_manual_freq',{mhz:document.getElementById('manualMHz').value},this)">Set MHz</button>`;
 document.getElementById('deviceControls').innerHTML=`
  <button onclick="ctrl('cycle_screen',{},this)">Screen ${d.settings.screen_brightness}%</button>
  <button onclick="ctrl('cycle_keyboard',{},this)">Keys ${d.settings.keyboard_brightness}%</button>
  <button onclick="ctrl('toggle_touch',{},this)">Touch ${d.settings.touch_enabled?'ON':'OFF'}</button>
  <button onclick="ctrl('toggle_dim',{},this)">Auto dim ${d.settings.auto_dim?'ON':'OFF'}</button>
  <button onclick="ctrl('toggle_log',{},this)">Logging ${d.logging.enabled?'ON':'OFF'}</button>
  <button onclick="ctrl('reset_counters',{},this)">Reset counters</button>`;
 document.getElementById('wifiControls').innerHTML=`
  <input id="wifiSsid" value="${esc(d.network.ssid||'')}" placeholder="SSID">
  <input id="wifiPass" value="" placeholder="Password" type="text">
  <button class="wide" onclick="ctrl('set_wifi',{ssid:document.getElementById('wifiSsid').value,pass:document.getElementById('wifiPass').value},this)">Save Wi-Fi</button>`;
}
async function refresh(){try{const r=await fetch('/api/status',{cache:'no-store'});const d=await r.json();lastData=d;
 document.getElementById('version').textContent=d.version||'';
 for(const id of ['gps','sonde','recovery','logging','frequency','online']){setPill(id==='frequency'?'freq':id,d.status[id],d.status_level[id])}
 const h=document.getElementById('headline'), hs=document.getElementById('headlineSub');
 if(d.sonde.heard){h.textContent='SONDE HEARD';h.style.color='var(--green)';hs.textContent=`${d.sonde.serial||'RS41'}  RSSI ${d.sonde.rssi_dbm} dBm  last frame ${age(d.sonde.last_seen_ms)}`}
 else{h.textContent='WAITING FOR SONDE';h.style.color='var(--amber)';hs.textContent=`Listening on ${num(d.frequency.mhz,3,' MHz')} ${d.frequency.country||''} ${d.frequency.site_name||''} ${d.frequency.site_code||''}`}
 document.getElementById('sondeRows').innerHTML=row('Serial',d.sonde.serial)+row('Frame',d.sonde.frame)+row('RSSI',d.sonde.rssi_dbm+' dBm')+row('Peak',d.sonde.peak_rssi_dbm+' dBm')+row('GPS',d.sonde.gps?'valid':'waiting')+row('Lat/Lon',d.sonde.gps?`${num(d.sonde.lat,6)}, ${num(d.sonde.lon,6)}`:'--')+row('Alt',num(d.sonde.alt_m,1,' m'))+row('Sats',d.sonde.sats)+(d.sonde.gps?`<a class="mapbtn" href="${mapsLink(d.sonde.lat,d.sonde.lon)}" target="_blank" rel="noopener">Open sonde in Google Maps</a>`:`<a class="mapbtn disabled">Google Maps waits for sonde GPS</a>`);
 document.getElementById('recoveryRows').innerHTML=row('Ready',d.recovery.ready?'yes':'no')+row('Range',dist(d.recovery.range_m))+row('Bearing',num(d.recovery.bearing_deg,0,'°'))+row('Elevation',num(d.recovery.elevation_deg,0,'°'))+row('Line distance',dist(d.recovery.line_m));
 document.getElementById('localRows').innerHTML=row('Fix',d.local.fix?'yes':'no')+row('Sats',d.local.sats)+row('HDOP',num(d.local.hdop,1))+row('Lat/Lon',d.local.fix?`${num(d.local.lat,6)}, ${num(d.local.lon,6)}`:'--')+row('Alt',num(d.local.alt_m,1,' m'));
 document.getElementById('systemRows').innerHTML=row('Battery',`${d.battery.percent}%  ${num(d.battery.voltage,2,' V')}`)+row('Frequency',num(d.frequency.mhz,3,' MHz'))+row('Country',d.frequency.country)+row('Site',`${d.frequency.site_name||'--'} ${d.frequency.site_code||''}`)+row('Source',d.frequency.source)+row('Preset',d.frequency.preset_mode?`${d.frequency.preset_index+1}/${d.frequency.preset_count}`:'manual')+row('Scan',d.frequency.scan?'on':'off')+row('Logging',d.logging.enabled?'enabled':(d.logging.available?'off':'unavailable'))+row('Wi-Fi',d.network.status)+row('IP',d.network.ip||'--');
 renderControls(d);
}catch(e){document.getElementById('headline').textContent='CONNECTION LOST';document.getElementById('headline').style.color='var(--red)';document.getElementById('headlineSub').textContent='Waiting for SondeDeck...'} }
refresh();setInterval(refresh,1000);
</script>
</body></html>
)rawliteral";
