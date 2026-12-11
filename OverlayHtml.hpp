// Archivo generado por tools/embed_overlay.py - no editar a mano.
#pragma once
#include <string>

namespace overlay_html {
    inline std::string get() {
        std::string out;
        out += R"OVL(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<title>Contador de Sección - Overlay</title>
<link rel="preconnect" href="https://fonts.googleapis.com">
<link href="https://fonts.googleapis.com/css2?family=Lilita+One&family=Nunito:wght@700;800&display=swap" rel="stylesheet">
<style>
  :root { --accent: #43f26b; --accent2: #2bd3ff; --scale: 1; }
  html, body { margin: 0; background: transparent; overflow: hidden; }
  body { font-family: 'Nunito', 'Segoe UI', sans-serif; color: #fff; }
  #wrap { transform: scale(var(--scale)); transform-origin: top left; padding: 14px; width: fit-content; }
  .card {
    position: relative; min-width: 300px; padding: 14px 20px 16px;
    background: linear-gradient(160deg, rgba(18,22,48,.88), rgba(8,10,24,.88));
    border: 3px solid rgba(255,255,255,.14); border-radius: 18px;
    box-shadow: 0 6px 24px rgba(0,0,0,.45), inset 0 0 0 1px rgba(255,255,255,.04);
    transition: opacity .4s, border-color .3s, box-shadow .3s;
  }
  .card.idle { opacity: .55; }
  .card.hit { border-color: var(--accent); box-shadow: 0 0 28px var(--accent), 0 6px 24px rgba(0,0,0,.45); }
  .top { display: flex; align-items: center; justify-content: space-between; gap: 16px; }
  .label { font-family: 'Lilita One', 'Arial Black', sans-serif; font-size: 20px; letter-spacing: .5px;
           text-transform: uppercase; color: var(--accent2); text-shadow: 0 2px 0 rgba(0,0,0,.6); }
  .level { font-size: 13px; opacity: .7; max-width: 220px; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
  .main { display: flex; align-items: baseline; gap: 10px; margin-top: 2px; }
  .count { font-family: 'Lilita One', 'Arial Black', sans-serif; font-size: 64px; line-height: 1;
           color: #fff; text-shadow: 0 3px 0 #000, 0 0 18px rgba(67,242,107,.35); display: inline-block; }
  .count.pop { animation: pop .55s cubic-bezier(.2,1.6,.4,1); }
  .times { font-family: 'Lilita One', sans-serif; font-size: 22px; opacity: .8; }
  .stats { display: flex; gap: 14px; font-size: 14px; font-weight: 800; opacity: .85; margin-top: 4px; }
  .stats b { color: var(--accent); }
  .bar { position: relative; height: 12px; margin-top: 12px; border-radius: 8px;
         background: rgba(255,255,255,.1); overflow: visible; }
  .fill { position: absolute; left: 0; top: 0; bottom: 0; width: 0; border-radius: 8px;
          background: linear-gradient(90deg, var(--accent2), var(--accent)); transition: width .12s linear; }
  .fill.passed { background: var(--accent); box-shadow: 0 0 12px var(--accent); }
  .marker { position: absolute; top: -5px; bottom: -5px; width: 4px; margin-left: -2px; border-radius: 2px;
            background: #fff; box-shadow: 0 0 6px #fff; }
  .pct { position: absolute; right: 0; top: -20px; font-size: 12px; font-weight: 800; opacity: .75; }
  .plus { position: absolute; right: 24px; top: 40px; font-family: 'Lilita One', sans-serif; font-size: 40px;
          color: var(--accent); text-shadow: 0 3px 0 #000; pointer-events: none; animation: rise 1.1s ease-out forwards; }
  .rand { margin-top: 10px; padding: 6px 10px; border-radius: 10px; font-weight: 800; font-size: 14px;
          background: linear-gradient(90deg, #ff3bd4, #7b5cff); box-shadow: 0 0 14px rgba(255,59,212,.6);
          opacity: 0; transform: translateY(-6px); transition: opacity .3s, transform .3s; }
  .rand.show { opacity: 1; transform: translateY(0); }
  .queue { font-size: 12px; font-weight: 800; opacity: .8; margin-top: 4px; }
  .err { font-size: 13px; color: #ffb4b4; margin-top: 6px; display: none; }
  .hide { display: none !important; }
  @keyframes pop { 0% { transform: scale(1); } 40% { transform: scale(1.45); color: var(--accent); } 100% { transform: scale(1); } }
  @keyframes rise { 0% { opacity: 0; transform: translateY(10px) scale(.6); } 20% { opacity: 1; transform: translateY(0) scale(1.1); }
                    100% { opacity: 0; transform: translateY(-40px) scale(1); } }
</style>
</head>
<body>
<div id="wrap">
  <div class="card idle" id="card">
    <div class="top">
      <div class="label" id="label">Pasé el 50%</div>
      <div class="level" id="level"></div>
    </div>
    <div class="main">
      <span class="count" id="count">0</span><span class="times">veces</span>
    </div>
    <div class="stats" id="stats">
      <span>Hoy: <b id="session">0</b></span>
      <span>Intentos: <b id="attempts">0</b></span>
      <span>Mejor: <b id="best">0%</b></span>
    </div>
    <div class="bar" id="bar">
      <div class="fill" id="fill"></div>
      <div class="marker" id="marker"></div>
      <div class="pct" id="pct">0%</div>
    </div>
    <div class="rand hide" id="rand"></div>
    <div class="queue hide" id="queue"></div>
    <div class="err" id="err">Esperando a Geometry Dash… (¿está el mod activo y el overlay en la carpeta del mod?)</div>
  </div>
</div>
<script>
// Parámetros opcionales en la URL:
//   ?bar=0        oculta la barra de progreso
//   ?stats=0      oculta Hoy / Intentos / Mejor
//   ?level=0      oculta el nombre del nivel
//   ?accent=ff3b6b  color principal (hex sin #)
//   ?scale=1.5    tamaño
//   ?random=0     oculta el aviso de íconos aleatorios
//   ?demo=1       datos de prueba para acomodar el overlay sin abrir el juego
const P = new URLSearchParams(location.search);
const $ = id => document.getElementById(id);
if (P.get('bar') === '0') $('bar').classList.add('hide');
if (P.get('stats') === '0') $('stats').classList.add('hide');
if (P.get('level') === '0') $('level').classList.add('hide');
if (P.get('accent')) document.documentElement.style.setProperty('--accent', '#' + P.get('accent').replace('#', ''));
if (P.get('scale')) document.documentElement.style.setProperty('--scale', P.get('scale'));

const showRandom = P.get('random') !== '0';
let last = null, hitTimer = null, randTimer = null;
const fmtPct = v => (Math.round(v * 10) / 10).toString().replace(/\.0$/, '');

function celebrate() {
  const c = $('count');
  c.classList.remove('pop'); void c.offsetWidth; c.classList.add('pop');
  const card = $('card');
  card.classList.add('hit');
  clearTimeout(hitTimer);
  hitTimer = setTimeout(() => card.classList.remove('hit'), 900);
  const plus = document.createElement('div');
  plus.className = 'plus'; plus.textContent = '+1';
  card.appendChild(plus);
  setTimeout(() => plus.remove(), 1200);
}

function render(d) {
  $('err').style.display = 'none';
  $('label').textContent = (d.label || 'Pasé el {target}%').replaceAll('{target}', fmtPct(d.target));
  $('level').textContent = d.level || '';
  $('count').textContent = d.count;
  $('session').textContent = d.session;
  $('attempts').textContent = d.attempts;
  $('best').textContent = fmtPct(d.best) + '%';
  const pct = d.inLevel ? Math.max(0, Math.min(100, d.percent)) : 0;
  $('fill').style.width = pct + '%';
  $('fill').classList.toggle('passed', d.inLevel && pct >= d.target);
  $('marker').style.left = d.target + '%';
  $('pct').textContent = d.inLevel ? fmtPct(pct) + '%' : '';
  $('card').classList.toggle('idle', !d.inLevel || !d.active);
  if (last && d.lastHit && d.lastHit !== last.lastHit) celebrate();
  if (showRandom && last && d.randomAt && d.randomAt !== last.randomAt) {
    const r = $('rand');
    r.textContent = '🎲 Íconos aleatorios por ' + (d.randomBy || 'alguien');
    r.classList.remove('hide');
    requestAnimationFrame(() => r.classList.add('show'));
    clearTimeout(randTimer);
    randTimer = setTimeout(() => { r.classList.remove('show'); setTimeout(() => r.classList.add('hide'), 300); }, 6000);
  }
  const q = d.randomPending || 0;
  $('queue').textContent = q > 0 ? '🎲 En cola: ' + q + (q === 1 ? ' canje' : ' canjes') : '';
  $('queue').classList.toggle('hide', !showRandom || q === 0);
  last = d;
}

async function tick() {
  try {
    const r = await fetch('contador.json?t=' + Date.now(), { cache: 'no-store' });
    const txt = await r.text();
    render(JSON.parse(txt));
  } catch (e) {
    // El archivo puede leerse justo mientras el juego lo escribe; se re)OVL";
        out += R"OVL(intenta.
    if (!last) $('err').style.display = 'block';
  }
  setTimeout(tick, 150);
}

function demo() {
  const d = { inLevel: true, active: true, level: 'Bloodbath', levelId: 10565740, percent: 0, target: 62,
              count: 7, session: 3, attempts: 41, best: 78, label: 'Pasé el {target}%', lastHit: 0 };
  let counted = false;
  setInterval(() => {
    d.percent += 0.6;
    if (!counted && d.percent >= d.target) { counted = true; d.count++; d.session++; d.lastHit = Date.now(); }
    if (d.percent > 85) {
      d.percent = 0; counted = false; d.attempts++;
      if (d.attempts % 2 === 0) { d.randomAt = Date.now(); d.randomBy = 'ViewerDePrueba'; }
    }
    d.best = Math.max(d.best, d.percent);
    render({ ...d });
  }, 50);
}

P.get('demo') === '1' ? demo() : tick();
</script>
</body>
</html>
)OVL";
        return out;
    }
}
