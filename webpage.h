#pragma once
// Matte-style control app served by the star at http://192.168.4.1 or http://star.local

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#17181b">
<meta name="apple-mobile-web-app-capable" content="yes">
<title>Christmas Star</title>
<style>
:root{--bg:#17181b;--card:#212226;--card2:#2a2b30;--line:#36383e;--text:#ebe8e2;--mute:#8e9097;--acc:#d8b06c;--accT:#1c1912;--r:20px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;background:var(--bg);color:var(--text);font:15px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;padding:18px 14px 40px}
.wrap{max-width:460px;margin:auto}
header{display:flex;align-items:center;justify-content:space-between;margin:2px 4px 16px}
h1{font-size:23px;font-weight:650;margin:0}
.sub{color:var(--mute);font-size:13px;margin-top:2px}
.pwr{width:52px;height:52px;border-radius:50%;border:0;background:var(--card2);color:var(--mute);display:grid;place-items:center;cursor:pointer;transition:.2s}
.pwr.on{background:var(--acc);color:var(--accT)}
.card{background:var(--card);border-radius:var(--r);padding:16px;margin-bottom:12px}
.card h2{font-size:11.5px;font-weight:650;text-transform:uppercase;letter-spacing:1.3px;color:var(--mute);margin:0 0 12px}
.prev{padding:10px 16px}
#preview{display:block;width:100%;max-height:340px}
.fx{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.chip{background:var(--card2);border:0;color:var(--text);border-radius:13px;padding:13px 4px;font-size:13px;cursor:pointer;transition:.15s}
.chip.on{background:var(--acc);color:var(--accT);font-weight:650}
.slots{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-bottom:14px}
.slot{background:var(--card2);border:2px solid transparent;border-radius:14px;padding:10px;display:flex;align-items:center;gap:9px;color:var(--text);font-size:13px;cursor:pointer}
.slot.on{border-color:var(--acc)}
.slot i{width:22px;height:22px;border-radius:50%;flex:none}
.sw{display:flex;flex-wrap:wrap;gap:10px}
.dot{width:34px;height:34px;border-radius:50%;border:0;cursor:pointer;position:relative}
.dot.add{background:var(--card2);color:var(--mute);font-size:20px;display:grid;place-items:center;overflow:hidden}
.dot.add input{position:absolute;inset:0;opacity:0;width:100%;height:100%;cursor:pointer}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px}
.row+.row{margin-top:14px}
.lbl{font-size:14px}.val{color:var(--mute);font-size:13px;min-width:38px;text-align:right}
input[type=range]{-webkit-appearance:none;appearance:none;width:100%;height:6px;border-radius:6px;background:var(--card2);outline:none;margin:10px 0 2px}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:22px;height:22px;border-radius:50%;background:var(--acc);border:0}
input[type=range]::-moz-range-thumb{width:22px;height:22px;border-radius:50%;background:var(--acc);border:0}
.seg{display:flex;background:var(--card2);border-radius:13px;padding:4px;gap:4px}
.seg button{flex:1;border:0;background:none;color:var(--mute);padding:9px 4px;border-radius:10px;font-size:13px;cursor:pointer}
.seg button.on{background:var(--line);color:var(--text)}
.tg{width:50px;height:30px;border-radius:15px;background:var(--card2);border:0;position:relative;cursor:pointer;flex:none;transition:.2s}
.tg::after{content:"";position:absolute;top:4px;left:4px;width:22px;height:22px;border-radius:50%;background:var(--mute);transition:.2s}
.tg.on{background:var(--acc)}.tg.on::after{left:24px;background:var(--accT)}
details summary{list-style:none;cursor:pointer;display:flex;justify-content:space-between;align-items:center}
details summary::-webkit-details-marker{display:none}
.field{width:100%;background:var(--card2);border:0;border-radius:12px;padding:12px;color:var(--text);font-size:14px;margin-top:10px;outline:none}
.btn{width:100%;margin-top:12px;background:var(--acc);color:var(--accT);border:0;border-radius:12px;padding:13px;font-weight:650;font-size:14px;cursor:pointer}
.note{color:var(--mute);font-size:12.5px;margin-top:10px}
.off .fx,.off .prev{opacity:.45}
</style></head><body>
<div class="wrap" id="app">
<header><div><h1>Christmas Star</h1><div class="sub" id="status">Connecting…</div></div>
<button class="pwr" id="pwr" aria-label="Power"><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"><path d="M12 3v8"/><path d="M6.3 7.2a8 8 0 1 0 11.4 0"/></svg></button></header>

<div class="card prev"><svg id="preview" viewBox="0 0 100 100"></svg></div>

<div class="card"><h2>Effects</h2><div class="fx" id="fx"></div></div>

<div class="card"><h2>Colours</h2>
<div class="slots">
 <div class="slot on" data-k="c1"><i id="s_c1"></i>Main</div>
 <div class="slot" data-k="c2"><i id="s_c2"></i>Second</div>
 <div class="slot" data-k="cc"><i id="s_cc"></i>Centre</div>
</div>
<div class="sw" id="sw"></div></div>

<div class="card"><h2>Light</h2>
 <div class="row"><span class="lbl">Brightness</span><span class="val" id="v_bri"></span></div>
 <input type="range" id="bri" min="3" max="255">
 <div class="row" style="margin-top:12px"><span class="lbl">Speed</span><span class="val" id="v_speed"></span></div>
 <input type="range" id="speed" min="1" max="10">
</div>

<div class="card"><h2>Centre LED</h2>
 <div class="seg" id="cm"><button data-v="0">Steady</button><button data-v="1">Pulse</button><button data-v="2">Rainbow</button><button data-v="3">Off</button></div>
</div>

<div class="card"><h2>Auto play</h2>
 <div class="row"><span class="lbl">Cycle through effects</span><button class="tg" id="auto" aria-label="Auto play"></button></div>
 <div class="seg" id="cycle" style="margin-top:14px"><button data-v="15">15 s</button><button data-v="30">30 s</button><button data-v="60">1 min</button><button data-v="120">2 min</button></div>
</div>

<div class="card"><details><summary><h2 style="margin:0">Wi-Fi</h2><span class="val" id="wstat"></span></summary>
 <input class="field" id="ssid" placeholder="Home Wi-Fi name" autocomplete="off">
 <input class="field" id="pass" type="password" placeholder="Password">
 <button class="btn" id="wsave">Save &amp; restart</button>
 <div class="note">After restart, open <b>star.local</b> on your home network. The Christmas-Star hotspot (192.168.4.1) always stays on as a backup.</div>
</details></div>
</div>

<script>
const $=id=>document.getElementById(id);
const PRESETS=['ffb45a','ffd27a','ff2a1a','18c850','2f6bff','9b4dff','bfe9ff','ff5fa8','ffffff'];
let S={},slot='c1',drag=false,built=false;

function api(q){return fetch(q).then(r=>r.json()).then(s=>{S=s;render();return s})}
function set(k,v){return api('/set?'+k+'='+encodeURIComponent(v))}
const busy={},queue={};
function live(k,v){queue[k]=v;if(busy[k])return;busy[k]=1;const val=queue[k];delete queue[k];
  set(k,val).catch(()=>{}).finally(()=>{busy[k]=0;if(k in queue)live(k,queue[k])})}

function segOn(id,v){[...$(id).children].forEach(b=>b.classList.toggle('on',b.dataset.v==v))}

function render(){
  if(!built){built=true;
    $('fx').innerHTML='';
    S.names.forEach((n,i)=>{const b=document.createElement('button');b.className='chip';b.textContent=n;b.onclick=()=>set('effect',i);$('fx').appendChild(b)});
    $('ssid').value=S.ssid||'';
  }
  [...$('fx').children].forEach((b,i)=>b.classList.toggle('on',i==S.effect));
  $('pwr').classList.toggle('on',!!S.power);$('app').classList.toggle('off',!S.power);
  ['c1','c2','cc'].forEach(k=>$('s_'+k).style.background='#'+S[k]);
  if(!drag){$('bri').value=S.bri;$('speed').value=S.speed}
  $('v_bri').textContent=Math.round(S.bri/2.55)+'%';$('v_speed').textContent=S.speed;
  segOn('cm',S.cm);segOn('cycle',S.cycle);
  $('auto').classList.toggle('on',!!S.auto);
  $('status').textContent=(S.power?S.names[S.effect]:'Off')+(S.auto&&S.power?' · auto':'');
  $('wstat').textContent=S.sta?(S.ip):'Hotspot only';
}

// controls
$('pwr').onclick=()=>set('power',S.power?0:1);
$('auto').onclick=()=>set('auto',S.auto?0:1);
[...$('cm').children].forEach(b=>b.onclick=()=>set('cm',b.dataset.v));
[...$('cycle').children].forEach(b=>b.onclick=()=>set('cycle',b.dataset.v));
['bri','speed'].forEach(id=>{const e=$(id);
  e.addEventListener('pointerdown',()=>drag=true);
  e.addEventListener('pointerup',()=>drag=false);
  e.addEventListener('change',()=>drag=false);
  e.oninput=()=>{if(id=='bri')$('v_bri').textContent=Math.round(e.value/2.55)+'%';else $('v_speed').textContent=e.value;live(id,e.value)}});
document.querySelectorAll('.slot').forEach(s=>s.onclick=()=>{slot=s.dataset.k;
  document.querySelectorAll('.slot').forEach(x=>x.classList.toggle('on',x==s))});
PRESETS.forEach(h=>{const d=document.createElement('button');d.className='dot';d.style.background='#'+h;
  d.onclick=()=>{S[slot]=h;$('s_'+slot).style.background='#'+h;set(slot,h)};$('sw').appendChild(d)});
const add=document.createElement('label');add.className='dot add';add.innerHTML='+<input type="color">';
add.querySelector('input').oninput=e=>{const h=e.target.value.slice(1);$('s_'+slot).style.background='#'+h;live(slot,h)};
$('sw').appendChild(add);
$('wsave').onclick=()=>{const q='ssid='+encodeURIComponent($('ssid').value)+'&pass='+encodeURIComponent($('pass').value);
  fetch('/wifi?'+q).catch(()=>{});$('wsave').textContent='Restarting… reconnect in 15 s'};

// live preview of the real LEDs
let dots=[],halos=[];
function buildPreview(L){
  const xs=L.x,ys=L.y,n=xs.length,pad=14;
  const minX=Math.min(...xs)-pad,maxX=Math.max(...xs)+pad,minY=Math.min(...ys)-pad,maxY=Math.max(...ys)+pad;
  const svg=$('preview');svg.setAttribute('viewBox',`${minX} ${minY} ${maxX-minX} ${maxY-minY}`);
  const NS='http://www.w3.org/2000/svg';
  const pl=document.createElementNS(NS,'polygon');
  pl.setAttribute('points',xs.slice(0,n-1).map((x,i)=>x+','+ys[i]).join(' '));
  pl.setAttribute('fill','#1b1c20');pl.setAttribute('stroke','#2e3035');pl.setAttribute('stroke-width','9');pl.setAttribute('stroke-linejoin','round');
  svg.appendChild(pl);
  for(let i=0;i<n;i++){
    const h=document.createElementNS(NS,'circle');h.setAttribute('cx',xs[i]);h.setAttribute('cy',ys[i]);h.setAttribute('r',i==n-1?11:6.5);h.setAttribute('opacity','0');
    const d=document.createElementNS(NS,'circle');d.setAttribute('cx',xs[i]);d.setAttribute('cy',ys[i]);d.setAttribute('r',i==n-1?5:2.8);d.setAttribute('fill','#2c2d32');
    svg.appendChild(h);svg.appendChild(d);halos.push(h);dots.push(d);
  }
}
function poll(){
  fetch('/leds').then(r=>r.text()).then(t=>{
    for(let i=0;i<dots.length;i++){const h=t.substr(i*6,6);
      const m=Math.max(parseInt(h.substr(0,2),16),parseInt(h.substr(2,2),16),parseInt(h.substr(4,2),16));
      if(m<8){dots[i].setAttribute('fill','#2c2d32');halos[i].setAttribute('opacity','0')}
      else{dots[i].setAttribute('fill','#'+h);halos[i].setAttribute('fill','#'+h);halos[i].setAttribute('opacity',(m/255*.28).toFixed(2))}}
    setTimeout(poll,180)
  }).catch(()=>setTimeout(poll,1000))
}
api('/state').then(()=>fetch('/layout')).then(r=>r.json()).then(L=>{buildPreview(L);poll()})
  .catch(()=>{$('status').textContent='Star not reachable'});
setInterval(()=>{if(!drag)api('/state').catch(()=>{$('status').textContent='Star not reachable'})},4000);
</script></body></html>
)rawliteral";
