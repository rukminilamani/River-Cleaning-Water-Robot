// AUTO-GENERATED from dashboard_source/index.html by make_dashboard_h.py - edit index.html, not this file.
#pragma once
#include <pgmspace.h>

static const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#07141d">
<title>River Cleaner</title>
<style>
:root{--abyss:#07141d;--hull:#0e2230;--hull2:#143040;--line:#244a5e;--text:#e8f2f7;--muted:#8fa9b8;
--buoy:#ffb02e;--buoy-ink:#2a1a00;--kelp:#35c9a5;--flare:#ff4d4f;--water:#0a2f40}
*{box-sizing:border-box}
html,body{margin:0}
body{background:var(--abyss);color:var(--text);font:15px/1.45 Bahnschrift,"DIN Alternate","Segoe UI",Roboto,system-ui,sans-serif;
font-variant-numeric:tabular-nums;-webkit-tap-highlight-color:transparent;padding:env(safe-area-inset-top) 0 env(safe-area-inset-bottom)}
.wrap{max-width:1180px;margin:0 auto;padding:16px}
button{font:inherit;color:inherit;cursor:pointer;touch-action:manipulation;user-select:none;-webkit-user-select:none}
:focus-visible{outline:2px solid var(--buoy);outline-offset:2px}

/* header */
.top{display:flex;flex-wrap:wrap;gap:12px 24px;justify-content:space-between;align-items:center;margin-bottom:16px}
h1{margin:0;font-size:24px;font-weight:800;letter-spacing:.16em}
.sub{margin:2px 0 0;font-size:11px;letter-spacing:.24em;color:var(--muted)}
.sys{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
.pill{display:flex;align-items:center;gap:8px;padding:6px 12px;border:1px solid var(--line);border-radius:999px;background:var(--hull);font-size:13px}
.pill small{color:var(--muted);font-size:12px}
.dot{width:9px;height:9px;border-radius:50%;background:var(--muted);flex:none}
.dot.ok{background:var(--kelp);box-shadow:0 0 0 3px rgba(53,201,165,.18)}
.dot.bad{background:var(--flare);box-shadow:0 0 0 3px rgba(255,77,79,.18)}

/* layout */
.grid{display:grid;gap:14px;grid-template-columns:5fr 7fr;grid-template-areas:"vessel camera" "drive conveyor" "waste load" "sensors sensors" "health health"}
.vessel{grid-area:vessel}.drive{grid-area:drive}.conveyor{grid-area:conveyor}.camera{grid-area:camera}.sensors{grid-area:sensors}.waste{grid-area:waste}.load{grid-area:load}.health{grid-area:health}
@media(max-width:860px){.grid{grid-template-columns:1fr;grid-template-areas:"vessel" "drive" "conveyor" "load" "waste" "camera" "sensors" "health"}}
.card{background:var(--hull);border:1px solid var(--line);border-radius:16px;padding:16px;min-width:0}
.card h2{margin:0 0 12px;font-size:14px;font-weight:600;color:var(--muted)}
.row{display:flex;justify-content:space-between;align-items:center;gap:12px}
.banner{background:rgba(255,77,79,.14);border:1px solid var(--flare);color:#ffd5d6;border-radius:12px;padding:10px 14px;margin-bottom:14px}
.toast{position:fixed;left:50%;bottom:22px;transform:translateX(-50%);background:var(--hull2);border:1px solid var(--line);padding:8px 16px;border-radius:999px;opacity:0;transition:opacity .2s;pointer-events:none;z-index:9}
.toast.show{opacity:1}
body.offline .ctrl{opacity:.4;pointer-events:none}

/* vessel */
.mode{font-size:30px;font-weight:800;letter-spacing:.06em}
.mode.m-stopped{color:var(--flare)}.mode.m-forward,.mode.m-backward,.mode.m-left,.mode.m-right{color:var(--buoy)}
.speed{display:flex;align-items:baseline;gap:4px;margin:6px 0 8px}
.speed b{font-size:64px;line-height:1;font-weight:800}.speed span{font-size:26px;color:var(--muted)}
.bar{position:relative;height:14px;border-radius:7px;background:#0a1b26;overflow:hidden}
.bar>i{display:block;height:100%;width:0;background:var(--buoy);transition:width .35s ease}
.bar::after{content:"";position:absolute;inset:0;background:repeating-linear-gradient(90deg,transparent 0 calc(5% - 2px),var(--hull) calc(5% - 2px) 5%)}
.actual{margin:8px 0 14px;font-size:13px;color:var(--muted)}
.scene{position:relative;height:210px;border-radius:12px;overflow:hidden;background:var(--water);border:1px solid var(--line)}
.water{position:absolute;inset:0;background-image:url("data:image/svg+xml;utf8,<svg xmlns='http://www.w3.org/2000/svg' width='120' height='120'><path d='M0 30Q15 22 30 30T60 30T90 30T120 30' fill='none' stroke='%2338a3c4' stroke-width='1.5' opacity='.5'/><path d='M0 90Q15 82 30 90T60 90T90 90T120 90' fill='none' stroke='%2338a3c4' stroke-width='1.5' opacity='.35'/></svg>");
background-size:120px 120px;animation:flowF var(--flow,18s) linear infinite}
.scene[data-mode=BACKWARD] .water{animation-name:flowB}
.boat{position:absolute;left:50%;top:50%;width:70px;height:116px;margin:-58px 0 0 -35px;animation:bob 3.2s ease-in-out infinite}
.scene[data-mode=LEFT] .boat{animation:spinL 8s linear infinite}
.scene[data-mode=RIGHT] .boat{animation:spinR 8s linear infinite}
.scene[data-mode=FORWARD] .boat,.scene[data-mode=BACKWARD] .boat{animation-duration:1.6s}
.scene[data-conv="1"] .belt-line{animation:dash .8s linear infinite}
@keyframes flowF{to{background-position:0 120px}}
@keyframes flowB{to{background-position:0 -120px}}
@keyframes bob{50%{transform:translateY(-3px)}}
@keyframes spinL{to{transform:rotate(-360deg)}}
@keyframes spinR{to{transform:rotate(360deg)}}
@keyframes dash{to{stroke-dashoffset:-8}}

/* drive pad */
.pad{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;max-width:420px;margin:0 auto}
.btn{border:1px solid var(--line);background:var(--hull2);border-radius:14px;min-height:84px;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;
font-weight:700;transition:transform .12s,background .15s,border-color .15s,color .15s}
.btn:hover{border-color:var(--buoy)}
.btn:active,.btn.kp{transform:translateY(2px) scale(.97)}
.btn .arr{font-size:26px;line-height:1}.btn .lbl{font-size:13px}
.btn.on{background:var(--buoy);border-color:var(--buoy);color:var(--buoy-ink)}
.pips{display:flex;gap:3px;margin-top:4px;height:4px}
.pips i{width:12px;height:4px;border-radius:2px;background:rgba(255,255,255,.18)}
.pips i.f{background:var(--buoy)}
.btn.on .pips i{background:rgba(0,0,0,.25)}.btn.on .pips i.f{background:var(--buoy-ink)}
.pad .fwd{grid-column:2}.pad .lft{grid-column:1;grid-row:2}.pad .stop{grid-column:2;grid-row:2}.pad .rgt{grid-column:3;grid-row:2}.pad .bwd{grid-column:2;grid-row:3}
.stop{background:var(--flare);border-color:#ff8a8c;color:#fff;border-radius:50%;aspect-ratio:1;min-height:0;font-size:18px;letter-spacing:.12em;font-weight:800;box-shadow:0 0 0 4px rgba(255,77,79,.2)}
.stop:hover{border-color:#fff}
.spd{display:flex;align-items:center;gap:10px;margin-top:14px;font-size:13px;color:var(--muted)}.spd input{flex:1;accent-color:var(--accent,#2dd4bf)}.spd b{min-width:42px;text-align:right;color:var(--text)}
.camip{display:flex;gap:8px;margin:0 0 10px}.camip input{flex:1;min-width:0;padding:8px 10px;border-radius:8px;border:1px solid var(--line);background:transparent;color:var(--text);font:inherit}
.hint{margin:14px 0 0;text-align:center;font-size:12px;color:var(--muted)}

/* conveyor */
.big{font-size:38px;font-weight:800;line-height:1}.big span{font-size:18px;color:var(--muted);font-weight:600}
.state{display:flex;align-items:center;gap:8px;font-weight:700}
.sw{width:64px;height:34px;border-radius:17px;border:1px solid var(--line);background:#0a1b26;position:relative;transition:background .2s}
.sw::after{content:"";position:absolute;top:3px;left:3px;width:26px;height:26px;border-radius:50%;background:var(--muted);transition:transform .2s,background .2s}
.sw[aria-checked=true]{background:rgba(53,201,165,.25);border-color:var(--kelp)}
.sw[aria-checked=true]::after{transform:translateX(30px);background:var(--kelp)}
.lv{display:flex;align-items:center;gap:10px;margin:14px 0}
.lv .btn{min-height:48px;width:64px;font-size:24px;flex:none}
.lvls{display:flex;gap:6px;flex:1}
.lvl{flex:1;height:48px;border-radius:10px;border:1px solid var(--line);background:#0a1b26;font-size:12px;color:var(--muted)}
.lvl.f{background:var(--buoy);color:var(--buoy-ink);border-color:var(--buoy);font-weight:700}
.belt{height:44px;border-radius:10px;overflow:hidden;border:1px solid var(--line);background:#0a1b26}
.slats{height:100%;background:repeating-linear-gradient(90deg,#1b3b4d 0 18px,#2b5a72 18px 22px);animation:belt var(--belt,2s) linear infinite;animation-play-state:paused}
.belt.run .slats{animation-play-state:running}
@keyframes belt{to{background-position:22px 0}}

/* camera */
.cam{position:relative;aspect-ratio:4/3;background:#050d13;border-radius:12px;overflow:hidden;border:1px solid var(--line)}
.cam img{width:100%;height:100%;object-fit:contain;display:block}
.cam .off{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px;text-align:center;color:var(--muted);padding:12px}
.cam .off b{color:var(--text);font-size:16px}

/* sensors */
.sens{display:grid;gap:12px;grid-template-columns:1fr 2.2fr}
.thum{display:grid;gap:12px;grid-template-rows:repeat(3,1fr)}
@media(max-width:860px){.sens{grid-template-columns:1fr}.thum{grid-template-columns:1fr 1fr;grid-template-rows:auto}.thum .tile:last-child{grid-column:span 2}}
.tile{border:1px solid var(--line);border-radius:12px;padding:14px;background:var(--hull2)}
.tile .k{color:var(--muted);font-size:13px}
.tile .v{font-size:34px;font-weight:800;line-height:1.2}.tile .v span{font-size:16px;color:var(--muted);font-weight:600}
.tile .f{font-size:12px;color:var(--flare);min-height:16px}
.chip{padding:3px 12px;border-radius:999px;font-size:12px;font-weight:700;border:1px solid currentColor}
.chip.LOW{color:var(--kelp)}.chip.MEDIUM{color:var(--buoy)}.chip.HIGH{color:var(--flare)}
.tds{position:relative;height:14px;border-radius:7px;background:#0a1b26;margin:10px 0 4px}
.tds>i{display:block;height:100%;width:0;border-radius:7px;background:var(--kelp);transition:width .5s ease,background .3s}
.tds .tick{position:absolute;top:-3px;bottom:-3px;width:2px;background:var(--text);opacity:.5}
.note{font-size:12px;color:var(--muted);margin:6px 0 10px}
canvas{display:block;width:100%;height:140px}


/* tags, mini buttons */
.tag{display:inline-block;font-size:11px;font-weight:700;letter-spacing:.08em;color:var(--buoy);border:1px solid var(--buoy);border-radius:6px;padding:1px 7px;vertical-align:middle}
.mini{border:1px solid var(--line);background:var(--hull2);border-radius:10px;padding:6px 14px;font-size:13px}
.mini:hover{border-color:var(--buoy)}
.src{font-size:11px;color:var(--muted);margin-top:8px}

/* ultrasonic waste detection */
.us{display:grid;grid-template-columns:minmax(150px,220px) 1fr;gap:16px;align-items:center}
@media(max-width:520px){.us{grid-template-columns:1fr}}
.us svg{width:100%;height:auto;display:block;margin:0 auto}
.cone{fill:rgba(143,169,184,.10);stroke:var(--line);stroke-width:1}
.us[data-st="0"] .cone{fill:rgba(53,201,165,.10)}
.us[data-st="1"] .cone{fill:rgba(255,77,79,.16);stroke:var(--flare)}
.zone{fill:none;stroke:var(--buoy);stroke-width:1;stroke-dasharray:4 3;opacity:.8}
.pulse{fill:none;stroke:var(--kelp);stroke-width:2;vector-effect:non-scaling-stroke;opacity:0;transform-box:fill-box;transform-origin:center}
.us[data-st="0"] .pulse,.us[data-st="1"] .pulse{animation:ping 2.4s ease-out infinite}
.us[data-st="1"] .pulse{stroke:var(--flare)}
.pulse.p2{animation-delay:.8s!important}.pulse.p3{animation-delay:1.6s!important}
@keyframes ping{0%{transform:scale(1);opacity:.8}100%{transform:scale(22);opacity:0}}
#usObj{opacity:0;transition:opacity .35s ease,transform .35s ease}
#usTick{opacity:0;transition:opacity .3s}
.ust{font-size:22px;font-weight:800;letter-spacing:.04em}
.us[data-st="0"] .ust{color:var(--kelp)}.us[data-st="1"] .ust{color:var(--flare)}.us[data-st="2"] .ust{color:var(--muted)}
.usd{font-size:40px;font-weight:800;line-height:1.1}.usd span{font-size:18px;color:var(--muted);font-weight:600}

/* simulated garbage load */
.loadrow{display:flex;gap:18px;align-items:flex-end}
.bin{position:relative;width:110px;height:140px;flex:none;border:2px solid var(--line);border-top:none;border-radius:0 0 16px 16px;overflow:hidden;background:#0a1b26}
.bin>i{position:absolute;left:0;right:0;bottom:0;height:0;transition:height .8s ease;
  background:repeating-linear-gradient(135deg,#7a5a1a 0 8px,#a07a24 8px 14px,#5d4412 14px 20px)}
.bin.run>i{animation:jig 1.2s ease-in-out infinite}
@keyframes jig{50%{filter:brightness(1.25)}}
.bin::after{content:"";position:absolute;inset:0;background:repeating-linear-gradient(0deg,transparent 0 calc(25% - 1px),rgba(255,255,255,.12) calc(25% - 1px) 25%)}
.loadnum{font-size:38px;font-weight:800;line-height:1}.loadnum span{font-size:16px;color:var(--muted);font-weight:600}

/* system health */
.hgrid{display:grid;gap:8px 18px;grid-template-columns:repeat(auto-fill,minmax(230px,1fr))}
.hrow{display:flex;align-items:center;gap:10px;font-size:14px;padding:6px 0;border-bottom:1px solid rgba(36,74,94,.5)}
.hrow span{flex:1;color:var(--muted)}
body.offline .us,body.offline .load{opacity:.6}

@media(prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style>
</head>
<body class="offline">
<div class="wrap">
  <header class="top">
    <div>
      <h1>RIVER CLEANER</h1>
      <p class="sub">SMART AQUATIC WASTE COLLECTION AND WATER MONITORING SYSTEM</p>
    </div>
    <div class="sys">
      <div class="pill" title="Main controller"><i class="dot" id="espDot"></i><b id="espTxt">OFFLINE</b><small id="wifiTxt">Connecting…</small></div>
      <div class="pill" id="camPill" title="Click to type the ESP32-CAM address" style="cursor:pointer"><small>ESP32-CAM</small><i class="dot" id="camDot"></i><b id="camTxt">OFFLINE</b></div>
    </div>
  </header>

  <div class="banner" id="banner" hidden>Link lost: propulsion was stopped for safety. Press a drive button to take control again.</div>

  <main class="grid">
    <section class="card vessel" aria-label="Robot status">
      <h2>Robot status</h2>
      <div class="row"><div class="mode m-stopped" id="mode">STOPPED</div></div>
      <div class="speed"><b id="speedNum">0</b><span>%</span></div>
      <div class="bar" role="progressbar" aria-label="Commanded speed" aria-valuemin="0" aria-valuemax="100"><i id="speedBar"></i></div>
      <div class="actual" id="actual">Motor output  L 0%  R 0%</div>
      <div class="scene" id="scene" data-mode="STOPPED" data-conv="0">
        <div class="water"></div>
        <svg class="boat" viewBox="0 0 70 116" aria-hidden="true">
          <path d="M35 2C50 20 57 46 55 98Q35 112 15 98C13 46 20 20 35 2Z" fill="#e8f2f7" stroke="#9db8c6" stroke-width="1.5"/>
          <rect x="21" y="22" width="28" height="50" rx="5" fill="#0e2230"/>
          <line class="belt-line" x1="35" y1="24" x2="35" y2="70" stroke="#ffb02e" stroke-width="18" stroke-dasharray="4 4"/>
          <rect x="18" y="90" width="11" height="13" rx="2" fill="#244a5e"/>
          <rect x="41" y="90" width="11" height="13" rx="2" fill="#244a5e"/>
        </svg>
      </div>
    </section>

    <section class="card drive ctrl" aria-label="Movement control">
      <h2>Movement</h2>
      <div class="pad">
        <button class="btn dir fwd" data-cmd="MOVE_FORWARD" aria-label="Forward"><span class="arr">↑</span><span class="lbl">Forward</span><span class="pips"><i></i><i></i><i></i><i></i></span></button>
        <button class="btn dir lft" data-cmd="TURN_LEFT" aria-label="Turn left"><span class="arr">←</span><span class="lbl">Left</span></button>
        <button class="btn stop" data-cmd="STOP" aria-label="Stop">STOP</button>
        <button class="btn dir rgt" data-cmd="TURN_RIGHT" aria-label="Turn right"><span class="arr">→</span><span class="lbl">Right</span></button>
        <button class="btn dir bwd" data-cmd="MOVE_BACKWARD" aria-label="Backward"><span class="arr">↓</span><span class="lbl">Backward</span><span class="pips"><i></i><i></i><i></i><i></i></span></button>
      </div>
      <div class="spd"><label for="spdSlider">Set speed</label><input type="range" id="spdSlider" min="30" max="100" step="5" value="50"><b id="spdVal">50%</b></div>
      <p class="hint">Each press of Forward or Backward adds <span id="stepTxt">25</span>% speed (max 100%). W A S D or arrow keys drive, Space stops, G toggles the collector.</p>
    </section>

    <section class="card conveyor ctrl" aria-label="Garbage collection">
      <h2>Garbage collection</h2>
      <div class="row">
        <div>
          <div class="state"><i class="dot off" id="convDot"></i><span id="convState">STOPPED</span></div>
          <div class="big" id="convBig"><b id="convNum">50</b><span>%</span></div>
        </div>
        <button class="sw" id="convSw" role="switch" aria-checked="false" aria-label="Garbage collector power" data-cmd="CONV_TOGGLE"></button>
      </div>
      <div class="lv">
        <button class="btn" data-cmd="CONVEYOR_DOWN" aria-label="Slower">−</button>
        <div class="lvls">
          <button class="lvl" data-cmd="CONVEYOR_SPEED:25" data-v="25">25%</button>
          <button class="lvl" data-cmd="CONVEYOR_SPEED:50" data-v="50">50%</button>
          <button class="lvl" data-cmd="CONVEYOR_SPEED:75" data-v="75">75%</button>
          <button class="lvl" data-cmd="CONVEYOR_SPEED:100" data-v="100">100%</button>
        </div>
        <button class="btn" data-cmd="CONVEYOR_UP" aria-label="Faster">+</button>
      </div>
      <div class="belt" id="belt"><div class="slats"></div></div>
    </section>

    <section class="card camera" aria-label="Live camera">
      <div class="row"><h2>Live camera</h2><button class="mini" id="camRetry" type="button">Retry</button></div>
      <div class="camip"><input id="camIpIn" type="text" inputmode="decimal" autocomplete="off" placeholder="Camera IP, e.g. 192.168.4.2" aria-label="ESP32-CAM IP address"><button class="mini" id="camSave" type="button">Connect</button><button class="mini" id="camClear" type="button">Clear</button></div>
      <div class="cam">
        <img id="camImg" alt="Live view of the garbage collection area">
        <div class="off" id="camOff"><b>Camera offline</b><span id="camMsg">Waiting for the ESP32-CAM…</span></div>
      </div>
      <div class="src">The ESP32-CAM is a separate device. Your browser loads the video from it directly and checks its status; the robot controller does not. The robot keeps working if the camera is offline.</div>
    </section>

    <section class="card waste" aria-label="Waste detection">
      <h2>Waste detection <span class="tag">SR04M ULTRASONIC</span></h2>
      <div class="us" id="us" data-st="2">
        <svg viewBox="0 0 200 230" aria-hidden="true">
          <defs><clipPath id="coneClip"><polygon points="100,30 18,224 182,224"/></clipPath></defs>
          <polygon class="cone" points="100,30 18,224 182,224"/>
          <g clip-path="url(#coneClip)">
            <rect class="zone" id="usZone" x="0" y="60" width="200" height="60"/>
            <circle class="pulse" cx="100" cy="30" r="5"/><circle class="pulse p2" cx="100" cy="30" r="5"/><circle class="pulse p3" cx="100" cy="30" r="5"/>
          </g>
          <line id="usTick" x1="60" x2="140" y1="0" y2="0" stroke="#8fa9b8" stroke-width="1.5" stroke-dasharray="3 3"/>
          <g id="usObj"><ellipse cx="92" cy="-5" rx="15" ry="6" fill="#ffb02e"/><rect x="104" y="-14" width="9" height="14" rx="3" fill="#35c9a5" transform="rotate(20 108 -7)"/><circle cx="84" cy="-12" r="4" fill="#ff4d4f"/></g>
          <rect x="84" y="8" width="32" height="18" rx="4" fill="#244a5e" stroke="#8fa9b8"/>
          <circle cx="94" cy="17" r="4" fill="#0e2230"/><circle cx="106" cy="17" r="4" fill="#0e2230"/>
        </svg>
        <div>
          <div class="ust" id="usState">SENSOR UNAVAILABLE</div>
          <div class="usd"><b id="usDist">--</b> <span>cm</span></div>
          <div class="note" id="usNote">Detection zone: -- cm</div>
          <div class="note">An ultrasonic sensor measures distance only. It cannot tell garbage from a leaf, a fish or a wave, and "no echo" is never treated as "no waste".</div>
        </div>
      </div>
    </section>

    <section class="card load" aria-label="Garbage load">
      <h2 id="loadTitle">ESTIMATED GARBAGE LOAD — SIMULATED</h2>
      <div class="loadrow">
        <div class="bin" id="bin" aria-hidden="true"><i id="binFill"></i></div>
        <div style="flex:1;min-width:0">
          <div class="loadnum"><b id="loadV">0.00</b> <span id="loadUnit">kg (est.)</span></div>
          <div class="bar" style="margin:10px 0 4px" role="progressbar" aria-label="Estimated bin fill"><i id="loadBar"></i></div>
          <div class="note" id="loadPct">0% of simulated capacity</div>
          <button class="mini ctrl" type="button" data-cmd="LOAD_RESET">Empty bin (reset)</button>
        </div>
      </div>
      
    </section>

    <section class="card sensors" aria-label="Water and environment sensors">
      <h2>Sensors</h2>
      <div class="sens">
        <div class="thum">
          <div class="tile"><div class="k">Ambient temperature · DHT22</div><div class="v"><b id="tempV">--</b> <span>°C</span></div><div class="f" id="tempF"></div></div>
          <div class="tile"><div class="k">Ambient humidity · DHT22</div><div class="v"><b id="humV">--</b> <span>%</span></div><div class="f" id="humF"></div></div>
          <div class="tile"><div class="k">WATER TEMPERATURE · DS18B20</div><div class="v"><b id="wtV">--</b> <span>°C</span></div><div class="f" id="wtF"></div></div>
        </div>
        <div class="tile">
          <div class="row"><div><div class="k">WATER QUALITY · TDS sensor</div><div class="v"><b id="tdsV">--</b> <span>ppm</span></div></div><span class="chip" id="tdsChip">--</span></div>
          <div class="tds" aria-hidden="true"><i id="tdsBar"></i><span class="tick" id="tickLow"></span><span class="tick" id="tickHigh"></span></div>
          <div class="note">TDS counts dissolved solids only. It does not show whether water is safe to drink.</div>
          <div class="note" id="tdsC"></div>
          <canvas id="tdsGraph" aria-label="TDS history graph"></canvas>
          <div class="f" id="tdsF"></div>
        </div>
      </div>
    </section>

    <section class="card health" aria-label="System health">
      <h2>System health</h2>
      <div class="hgrid">
        <div class="hrow"><i class="dot" id="hEsp"></i><span>Main ESP32</span><b id="hEspT">--</b></div>
        <div class="hrow"><i class="dot" id="hWs"></i><span>WebSocket</span><b id="hWsT">--</b></div>
        <div class="hrow"><i class="dot" id="hCam"></i><span>ESP32-CAM (browser check)</span><b id="hCamT">--</b></div>
        <div class="hrow"><i class="dot" id="hDht"></i><span>DHT22</span><b id="hDhtT">--</b></div>
        <div class="hrow"><i class="dot" id="hWt"></i><span>DS18B20</span><b id="hWtT">--</b></div>
        <div class="hrow"><i class="dot" id="hTds"></i><span>TDS sensor</span><b id="hTdsT">--</b></div>
        <div class="hrow"><i class="dot" id="hUs"></i><span>SR04M ultrasonic</span><b id="hUsT">--</b></div>
        <div class="hrow"><i class="dot" id="hAge"></i><span>Last data received</span><b id="hAgeT">--</b></div>
        <div class="hrow"><i class="dot" id="hCtl"></i><span>Drive control</span><b id="hCtlT">--</b></div>
      </div>
    </section>
  </main>
</div>
<div class="toast" id="toast"></div>

<script>
(()=>{
'use strict';
const $=id=>document.getElementById(id);
const HOST=new URLSearchParams(location.search).get('host')||location.host;
let cfg={camIp:'',camPort:81,tdsLow:300,tdsHigh:600,tdsMax:1000,hb:250,sensMs:2000,ap:0,zMin:20,zMax:60,usMax:600,loadCap:5,lease:15000,step:25,minSpd:30};
let myId=0,lastRx=0,wsUp=false,flags={dht:null,wt:null,tds:null},usLast={d:null,st:2},ctrlId=0;
let ws=null,hbTimer=null,st=null,rssi=0,camOn=false,camStreaming=false,camTimer=null;
const hist=[],MAX_HIST=150,scene=$('scene'),camImg=$('camImg');
const MODE_BTN={FORWARD:'MOVE_FORWARD',BACKWARD:'MOVE_BACKWARD',LEFT:'TURN_LEFT',RIGHT:'TURN_RIGHT'};

/* ---------- helpers ---------- */
function tween(el,to,dec){
  if(to==null||isNaN(to)){el.textContent='--';el._v=null;return}
  const from=el._v==null?to:el._v;el._v=to;cancelAnimationFrame(el._r);
  const t0=performance.now(),D=350;
  const step=t=>{const p=Math.min(1,(t-t0)/D),e=1-Math.pow(1-p,3);
    el.textContent=(from+(to-from)*e).toFixed(dec);if(p<1)el._r=requestAnimationFrame(step)};
  el._r=requestAnimationFrame(step);
}
let toastT=0;
function toast(msg){const t=$('toast');t.textContent=msg;t.classList.add('show');clearTimeout(toastT);toastT=setTimeout(()=>t.classList.remove('show'),2200)}
function send(cmd){if(ws&&ws.readyState===1){ws.send(cmd);return true}return false}

/* ---------- connection to the main ESP32 ---------- */
function connect(){
  ws=new WebSocket('ws://'+HOST+'/ws');
  ws.onopen=()=>{lastRx=Date.now();setLink(true);clearInterval(hbTimer);hbTimer=setInterval(()=>send('PING'),cfg.hb)};
  ws.onclose=()=>{setLink(false);clearInterval(hbTimer);setTimeout(connect,1000)};
  ws.onerror=()=>{try{ws.close()}catch(e){}};
  ws.onmessage=e=>{let m;try{m=JSON.parse(e.data)}catch(x){return}route(m)};
}
function setLink(on){
  wsUp=on;
  document.body.classList.toggle('offline',!on);
  $('espDot').className='dot '+(on?'ok':'bad');
  $('espTxt').textContent=on?'ONLINE':'OFFLINE';
  wifiText(on);
  if(!on){renderUs({d:null,st:2});flags={dht:null,wt:null,tds:null,us:null}}
  refreshHealth();
}
function wifiText(on){
  $('wifiTxt').textContent=!on?'Reconnecting…':(cfg.ap?'Robot access point':'Wi-Fi Connected')+(rssi?'  '+rssi+' dBm':'');
}
function route(m){
  lastRx=Date.now();
  if(m.t==='hello')myId=m.id;
  else if(m.t==='us')renderUs(m);
  else if(m.t==='load')renderLoad(m);
  else if(m.t==='cfg'){Object.assign(cfg,m);$('spdSlider').min=cfg.minSpd;loadCam();renderCfg();startCam();drawUs(usLast.d,usLast.st)}
  else if(m.t==='state')renderState(m);
  else if(m.t==='sensor')renderSensor(m);
  else if(m.t==='err')toast(m.msg);
}
function renderCfg(){
  $('stepTxt').textContent=cfg.step;
  $('tickLow').style.left=Math.min(100,cfg.tdsLow/cfg.tdsMax*100)+'%';
  $('tickHigh').style.left=Math.min(100,cfg.tdsHigh/cfg.tdsMax*100)+'%';
}

/* ---------- state rendering (ESP32 is the source of truth) ---------- */
function renderState(s){
  st=s;
  const mode=$('mode');mode.textContent=s.mode;mode.className='mode m-'+s.mode.toLowerCase();
  scene.dataset.mode=s.mode;scene.dataset.conv=s.conv?1:0;
  const moving=s.mode==='FORWARD'||s.mode==='BACKWARD';
  scene.style.setProperty('--flow',(moving?6/(s.speed/25):s.mode==='STOPPED'?18:10).toFixed(2)+'s');
  tween($('speedNum'),s.speed,0);
  $('speedBar').style.width=s.speed+'%';
  $('speedBar').parentNode.setAttribute('aria-valuenow',s.speed);
  $('actual').textContent='Motor output  L '+s.actL+'%  R '+s.actR+'%';
  document.querySelectorAll('.dir').forEach(b=>{
    const on=MODE_BTN[s.mode]===b.dataset.cmd;
    b.classList.toggle('on',on);b.setAttribute('aria-pressed',on);
    b.querySelectorAll('.pips i').forEach((p,i)=>{p.hidden=i>=Math.round(100/cfg.step);p.classList.toggle('f',on&&i<s.speed/cfg.step)});
  });
  const run=!!s.conv;
  $('convState').textContent=run?'RUNNING':'STOPPED';
  $('convDot').className='dot '+(run?'ok':'');
  tween($('convNum'),s.convSpeed,0);
  $('convSw').setAttribute('aria-checked',run);
  document.querySelectorAll('.lvl').forEach(b=>b.classList.toggle('f',+b.dataset.v<=s.convSpeed));
  $('belt').classList.toggle('run',run);
  $('belt').style.setProperty('--belt',(2/(s.convSpeed/25)).toFixed(2)+'s');
  $('banner').hidden=!!s.link;
  $('bin').classList.toggle('run',run);
  ctrlId=s.ctrl||0;refreshHealth();
  const sl=$('spdSlider');if(s.set&&document.activeElement!==sl&&!sldT){sl.value=s.set;$('spdVal').textContent=s.set+'%'}
}
/* speed slider: sends SET_SPEED:n (applies now if moving, otherwise used by the next Forward/Backward) */
let sldT=0;
$('spdSlider').addEventListener('input',e=>{
  const v=+e.target.value;$('spdVal').textContent=v+'%';clearTimeout(sldT);
  sldT=setTimeout(()=>{sldT=0;send('SET_SPEED:'+v)},150);
});

/* ---------- sensors ---------- */
function level(p){return p<=cfg.tdsLow?'LOW':p<=cfg.tdsHigh?'MEDIUM':'HIGH'}
function renderSensor(s){
  rssi=s.rssi||0;wifiText(true);
  tween($('tempV'),s.temp,1);tween($('humV'),s.hum,0);tween($('wtV'),s.wtemp,1);
  flags.dht=!!s.dhtOk;flags.wt=!!s.wtOk;flags.tds=!!s.tdsOk;
  $('wtF').textContent=s.wtOk?'':'Probe not detected or invalid reading';
  $('tdsC').textContent=s.tdsOk?(s.tdsComp?'Temperature-compensated with the DS18B20 water temperature.':'Not compensated: assuming 25 °C because the water temperature is unavailable.'):'';
  $('tempF').textContent=s.dhtOk?'':'Sensor not responding';
  $('humF').textContent=s.dhtOk?'':'Sensor not responding';
  if(s.tds==null||!s.tdsOk){
    $('tdsF').textContent='TDS sensor reading invalid. Check wiring and calibration.';
    tween($('tdsV'),s.tds,0);$('tdsChip').textContent='--';$('tdsChip').className='chip';
  }else{
    $('tdsF').textContent='';tween($('tdsV'),s.tds,0);
    const lv=level(s.tds),c=$('tdsChip');c.textContent=lv;c.className='chip '+lv;
    const bar=$('tdsBar');bar.style.width=Math.min(100,s.tds/cfg.tdsMax*100)+'%';
    bar.style.background=lv==='LOW'?'var(--kelp)':lv==='MEDIUM'?'var(--buoy)':'var(--flare)';
    hist.push(s.tds);if(hist.length>MAX_HIST)hist.shift();
    drawGraph();
  }
  refreshHealth();
}
function drawGraph(){
  const c=$('tdsGraph'),r=c.getBoundingClientRect(),d=window.devicePixelRatio||1;
  if(!r.width)return;
  c.width=r.width*d;c.height=r.height*d;
  const g=c.getContext('2d');g.scale(d,d);g.clearRect(0,0,r.width,r.height);
  const L=38,B=18,T=8,R=8,W=r.width-L-R,H=r.height-T-B;
  const ymax=Math.max(100,Math.ceil(Math.max.apply(null,hist)*1.25/100)*100);
  const css=getComputedStyle(document.documentElement);
  g.font='11px system-ui,sans-serif';g.textBaseline='middle';
  g.strokeStyle=css.getPropertyValue('--line');g.fillStyle=css.getPropertyValue('--muted');g.lineWidth=1;
  for(let i=0;i<=4;i++){
    const y=T+H-H*i/4;g.beginPath();g.moveTo(L,y);g.lineTo(L+W,y);g.stroke();
    g.textAlign='right';g.fillText(Math.round(ymax*i/4),L-6,y);
  }
  g.textAlign='left';g.textBaseline='alphabetic';
  g.fillText('ppm',2,10);
  g.fillText('older',L,r.height-3);g.textAlign='right';g.fillText('now',L+W,r.height-3);
  const step=W/(MAX_HIST-1),X=i=>L+i*step,Y=v=>T+H-H*v/ymax;
  g.strokeStyle=css.getPropertyValue('--buoy');g.lineWidth=2;g.lineJoin='round';g.beginPath();
  hist.forEach((v,i)=>i?g.lineTo(X(i),Y(v)):g.moveTo(X(i),Y(v)));g.stroke();
  const n=hist.length-1;g.fillStyle=css.getPropertyValue('--buoy');
  g.beginPath();g.arc(X(n),Y(hist[n]),3.5,0,6.283);g.fill();
}

/* ---------- ultrasonic waste detection (driven only by ESP32 'us' messages) ---------- */
const US_TXT=['NO WASTE DETECTED','WASTE DETECTED','SENSOR UNAVAILABLE'];
function yOf(d){return 30+Math.min(1,d/(cfg.zMax*1.6))*194}
function drawUs(d,st){
  const z=$('usZone'),y0=yOf(cfg.zMin),y1=yOf(cfg.zMax);
  z.setAttribute('y',y0);z.setAttribute('height',Math.max(1,y1-y0));
  $('usNote').textContent='Detection zone: '+cfg.zMin+' to '+cfg.zMax+' cm from the sensor';
  const tick=$('usTick'),obj=$('usObj');
  if(d==null||st===2){tick.style.opacity=0;obj.style.opacity=0;return}
  const y=yOf(d);tick.setAttribute('y1',y);tick.setAttribute('y2',y);tick.style.opacity=.9;
  obj.style.transform='translateY('+y+'px)';
  obj.style.opacity=st===1?1:0;      /* marker only while the ESP32 reports WASTE DETECTED */
}
function renderUs(m){
  const st=(m.st===0||m.st===1)?m.st:2,d=st===2?null:m.d;
  usLast={d:d,st:st};flags.us=st!==2;
  $('us').dataset.st=st;$('usState').textContent=US_TXT[st];
  tween($('usDist'),d,1);drawUs(d,st);refreshHealth();
}

/* ---------- SIMULATED garbage load (labelled by the 'src' field the ESP32 sends) ---------- */
function renderLoad(m){
  const sim=m.src==='sim',pct=Math.max(0,Math.min(100,m.kg/m.cap*100));
  $('loadTitle').textContent=sim?'ESTIMATED GARBAGE LOAD — SIMULATED':'GARBAGE LOAD — MEASURED';
  $('loadUnit').textContent=sim?'kg (est.)':'kg';
  $('loadNote').hidden=!sim;
  $('loadV').textContent=m.kg.toFixed(2);
  $('binFill').style.height=pct+'%';$('loadBar').style.width=pct+'%';
  $('loadPct').textContent=Math.round(pct)+(sim?'% of simulated capacity':'% of capacity');
}

/* ---------- system health ---------- */
function setH(id,ok,txt){$(id).className='dot '+(ok===null?'':ok?'ok':'bad');$(id+'T').textContent=txt}
function sensH(id,v){setH(id,v==null?null:v,v==null?'no data':v?'OK':'NOT AVAILABLE')}
function refreshHealth(){
  const age=lastRx?(Date.now()-lastRx)/1000:null,stale=wsUp&&age!=null&&age>Math.max(5,cfg.sensMs*2.5/1000);
  setH('hEsp',wsUp&&!stale,wsUp?(stale?'NOT RESPONDING':'ONLINE'):'OFFLINE');
  setH('hWs',wsUp,wsUp?'CONNECTED':'RECONNECTING');
  setH('hCam',camOn,camOn?'ONLINE':'OFFLINE');
  sensH('hDht',flags.dht);sensH('hWt',flags.wt);sensH('hTds',flags.tds);sensH('hUs',flags.us);
  setH('hAge',wsUp&&!stale,age==null?'--':age.toFixed(1)+' s ago');
  setH('hCtl',null,!ctrlId?'Nobody (free)':ctrlId===myId?'You':'Another device');
}
setInterval(refreshHealth,500);

/* ---------- camera (separate ESP32-CAM, never blocks control) ---------- */
function setCam(on){
  camOn=on;refreshHealth();
  $('camDot').className='dot '+(on?'ok':'bad');$('camTxt').textContent=on?'ONLINE':'OFFLINE';
  $('camOff').style.display=on?'none':'flex';
  if(on)attachCam();else{camStreaming=false;camImg.removeAttribute('src')}
}
function attachCam(){
  if(!camOn||camStreaming||!cfg.camIp)return;
  camStreaming=true;camImg.src='http://'+cfg.camIp+':'+cfg.camPort+'/stream?t='+Date.now();
}
camImg.onerror=()=>{camStreaming=false;if(camOn)setTimeout(attachCam,2000)};
let camFails=0;   /* a single missed ping must NOT cut the video: only 4 misses in a row (about 12 s) mean OFFLINE */
async function pollCam(){
  if(!cfg.camIp){$('camMsg').textContent='Type the ESP32-CAM IP address above and press Connect.';setCam(false);return}
  if(!camOn)$('camMsg').textContent='Looking for '+cfg.camIp+' …';
  const ac=new AbortController(),to=setTimeout(()=>ac.abort(),3000);
  /* no-cors: we only learn 'reachable or not' (an opaque reply), which works without CORS headers on the camera */
  try{await fetch('http://'+cfg.camIp+'/ping',{signal:ac.signal,cache:'no-store',mode:'no-cors'});camFails=0;if(!camOn)setCam(true)}
  catch(e){
    if(camOn&&++camFails<4)return;      /* keep the stream running through short Wi-Fi hiccups */
    camFails=0;setCam(false);
    $('camMsg').textContent=(!cfg.ap&&/^192\.168\.4\./.test(cfg.camIp))
      ?'This device is not on the RiverBot Wi-Fi. Join "RiverBot", then open http://192.168.4.1 (the top bar should say "Robot access point").'
      :'Cannot reach '+cfg.camIp+'. Check the camera is powered and on the same Wi-Fi as this device.';
  }
  finally{clearTimeout(to)}
}
/* camera address is typed by hand. Accepted: 192.168.4.2   192.168.4.2:81   http://192.168.4.2:81/stream */
function parseCam(t){
  t=(t||'').trim().replace(/^https?:\/\//i,'').replace(/\/.*$/,'');
  const m=t.match(/^(\d{1,3}(?:\.\d{1,3}){3})(?::(\d{1,5}))?$/);
  if(!m||!m[1].split('.').every(n=>+n<=255))return null;
  const port=m[2]?+m[2]:0;if(port>65535)return null;
  return {ip:m[1],port:port};
}
function loadCam(){   /* saved address wins over anything the firmware sends */
  let ip='',port=0;
  try{ip=localStorage.getItem('camIp')||'';port=+(localStorage.getItem('camPort')||0)}catch(e){}
  cfg.camIp=ip;if(port)cfg.camPort=port;
}
function applyCam(c){
  try{
    if(c){localStorage.setItem('camIp',c.ip);if(c.port)localStorage.setItem('camPort',c.port);else localStorage.removeItem('camPort')}
    else{localStorage.removeItem('camIp');localStorage.removeItem('camPort')}
  }catch(e){}
  cfg.camIp=c?c.ip:'';if(c&&c.port)cfg.camPort=c.port;
  camFails=0;camStreaming=false;camImg.removeAttribute('src');setCam(false);pollCam();
}
$('camSave').addEventListener('click',()=>{
  const c=parseCam($('camIpIn').value);
  if(!c){toast('Enter the camera IP like 192.168.4.2');return}
  $('camIpIn').value=c.ip+(c.port?':'+c.port:'');
  applyCam(c);toast('Connecting to '+c.ip+' …');
});
$('camIpIn').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();$('camSave').click()}e.stopPropagation()});
$('camClear').addEventListener('click',()=>{$('camIpIn').value='';applyCam(null)});
$('camPill').addEventListener('click',()=>{$('camIpIn').scrollIntoView({block:'center'});$('camIpIn').focus()});
$('camRetry').addEventListener('click',()=>{camFails=0;camStreaming=false;camImg.removeAttribute('src');setCam(false);pollCam()});
function startCam(){if(camTimer)return;pollCam();camTimer=setInterval(pollCam,3000)}
loadCam();$('camIpIn').value=cfg.camIp?cfg.camIp+(localStorage.getItem('camPort')?':'+localStorage.getItem('camPort'):''):'';startCam();   /* works even before the robot connects */

/* ---------- user input ---------- */
function fire(cmd){
  if(cmd==='CONV_TOGGLE')cmd=st&&st.conv?'CONVEYOR_OFF':'CONVEYOR_ON';
  if(!send(cmd))toast('Not connected to the robot');
}
function flash(cmd){
  const el=document.querySelector('[data-cmd="'+(cmd==='CONV_TOGGLE'?'CONV_TOGGLE':cmd)+'"]');
  if(!el)return;el.classList.add('kp');setTimeout(()=>el.classList.remove('kp'),140);
}
document.querySelectorAll('[data-cmd]').forEach(b=>{
  b.addEventListener('pointerdown',e=>{e.preventDefault();fire(b.dataset.cmd)});
  b.addEventListener('click',e=>{if(e.detail===0)fire(b.dataset.cmd)}); /* keyboard activation only */
  b.addEventListener('contextmenu',e=>e.preventDefault());
});
const KEYS={w:'MOVE_FORWARD',arrowup:'MOVE_FORWARD',s:'MOVE_BACKWARD',arrowdown:'MOVE_BACKWARD',
  a:'TURN_LEFT',arrowleft:'TURN_LEFT',d:'TURN_RIGHT',arrowright:'TURN_RIGHT',' ':'STOP',g:'CONV_TOGGLE'};
addEventListener('keydown',e=>{
  if(e.ctrlKey||e.metaKey||e.altKey)return;
  const cmd=KEYS[e.key.toLowerCase()];
  if(!cmd)return;
  e.preventDefault();            /* no page scrolling */
  if(e.repeat)return;            /* holding a key must not keep stepping speed */
  flash(cmd);fire(cmd);
});
addEventListener('keyup',e=>{if(e.key===' ')e.preventDefault()}); /* Space must only STOP, never click a focused button */
addEventListener('resize',()=>{if(hist.length)drawGraph()});

connect();
})();
</script>
</body>
</html>
)rawliteral";
