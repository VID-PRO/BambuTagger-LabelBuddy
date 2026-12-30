#pragma once

#include <Arduino.h>

static const char kIndexHtml[] PROGMEM = R"CTHTML(<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>CtLabel-BT2Wifi · QL-600 → CT221B</title>
<link rel="icon" type="image/svg+xml" href="/favicon.svg">
<link rel="alternate icon" type="image/x-icon" href="/favicon.ico">
<link rel="apple-touch-icon" href="/assets/apple-touch-icon.png">
<style>
:root{
  --bg:#0b0f14; --panel:#121821; --panel2:#0e141c; --line:#243041; --line2:#1a2433;
  --text:#e8eef6; --muted:#93a2b7; --accent:#00c64d; --accent2:#3ee27f;
  --warn:#ffb020; --err:#ff5f5f; --blue:#4aa8ff; --radius:16px;
  --mono:ui-monospace,SFMono-Regular,Menlo,Consolas,"Liberation Mono",monospace;
}
*{box-sizing:border-box}
html,body{margin:0;padding:0}
body{
  background:radial-gradient(1100px 520px at 85% -10%,rgba(0,198,77,.13),transparent 60%),
             radial-gradient(800px 480px at -10% 10%,rgba(74,168,255,.08),transparent 60%),var(--bg);
  color:var(--text);font:15px/1.5 Inter,system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
  min-height:100vh;
}
a{color:var(--accent2);text-decoration:none}
a:hover{text-decoration:underline}
.wrap{max-width:1240px;margin:0 auto;padding:24px 18px 40px}
header.top{display:flex;gap:16px;align-items:center;justify-content:space-between;flex-wrap:wrap;margin-bottom:18px}
.brand{display:flex;gap:14px;align-items:center;min-width:260px;flex-wrap:wrap}
.brand-logo{display:block;height:38px;width:auto;max-width:100%;flex:0 0 auto}
.brand-sep{width:1px;height:36px;background:var(--line);flex:0 0 auto}
h1{font-size:21px;line-height:1.15;margin:0;letter-spacing:-.2px}
.brand p{margin:3px 0 0;color:var(--muted);font-size:12.5px}
.pills{display:flex;gap:8px;flex-wrap:wrap}
.pill{
  display:inline-flex;align-items:center;gap:7px;padding:6px 11px;border-radius:999px;
  background:var(--panel);border:1px solid var(--line);font-size:12.5px;color:var(--muted);white-space:nowrap;
}
.pill::before{content:"";width:8px;height:8px;border-radius:50%;background:#66768c;flex:0 0 auto}
.pill.ok{color:#c9f7db;border-color:rgba(0,198,77,.45);background:rgba(0,198,77,.10)}
.pill.ok::before{background:var(--accent);box-shadow:0 0 10px rgba(0,198,77,.8)}
.pill.warn{color:#ffe1ad;border-color:rgba(255,176,32,.45);background:rgba(255,176,32,.09)}
.pill.warn::before{background:var(--warn);box-shadow:0 0 10px rgba(255,176,32,.6)}
.pill.err{color:#ffd0d0;border-color:rgba(255,95,95,.45);background:rgba(255,95,95,.09)}
.pill.err::before{background:var(--err);box-shadow:0 0 10px rgba(255,95,95,.6)}
.pill.busy{color:#cfe6ff;border-color:rgba(74,168,255,.45);background:rgba(74,168,255,.10)}
.pill.busy::before{background:var(--blue);box-shadow:0 0 10px rgba(74,168,255,.7);animation:pulse 1s infinite}
@keyframes pulse{50%{opacity:.35}}
.banner{
  background:linear-gradient(135deg,rgba(255,176,32,.14),rgba(255,176,32,.04));
  border:1px solid rgba(255,176,32,.38);border-radius:var(--radius);padding:13px 16px;margin-bottom:16px;
  color:#ffe3b3;font-size:13.5px;line-height:1.55;
}
.banner b{color:#fff2d6}
.hidden{display:none !important}
.grid{display:grid;grid-template-columns:minmax(0,1.02fr) minmax(0,.98fr);gap:16px;align-items:start}
.col{display:flex;flex-direction:column;gap:16px;min-width:0}
.card{
  background:linear-gradient(180deg,rgba(21,29,41,.96),rgba(16,22,32,.96));
  border:1px solid var(--line);border-radius:var(--radius);padding:17px 18px;
  box-shadow:0 14px 34px rgba(0,0,0,.22);min-width:0;
}
.card h2{font-size:13px;text-transform:uppercase;letter-spacing:.09em;color:var(--muted);margin:0 0 12px;display:flex;align-items:center;gap:8px}
.card h2 .dot{width:7px;height:7px;border-radius:50%;background:var(--accent);box-shadow:0 0 8px rgba(0,198,77,.7)}
.card h2 .right{margin-left:auto;text-transform:none;letter-spacing:0;font-weight:500;font-size:12px;color:var(--muted)}
.kv{display:grid;grid-template-columns:128px minmax(0,1fr);gap:7px 12px;font-size:13.5px}
.kv .k{color:var(--muted)}
.kv .v{min-width:0;overflow-wrap:anywhere}
.mono{font-family:var(--mono);font-size:12.5px}
.state{font-weight:600}
.state.ok{color:var(--accent2)} .state.warn{color:var(--warn)} .state.err{color:var(--err)} .state.busy{color:var(--blue)}
.address{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.address .addr{
  font-family:var(--mono);font-size:14px;background:var(--panel2);border:1px solid var(--line2);
  padding:7px 10px;border-radius:9px;color:#d9f7e4;flex:1 1 auto;min-width:170px;overflow-wrap:anywhere;
}
.statgrid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:9px;margin-top:12px}
.stat{background:var(--panel2);border:1px solid var(--line2);border-radius:11px;padding:9px 10px;min-width:0}
.stat .n{font-size:18px;font-weight:700;line-height:1.15}
.stat .l{font-size:11px;color:var(--muted);text-transform:uppercase;letter-spacing:.06em;margin-top:2px}
.note{font-size:12.5px;color:var(--muted);line-height:1.55;margin:10px 0 0}
.note b{color:#c7d3e3;font-weight:600}
.note code,code.inline{font-family:var(--mono);font-size:12px;background:var(--panel2);border:1px solid var(--line2);padding:1px 5px;border-radius:5px;color:#cfe7da}
.btnrow{display:flex;gap:8px;flex-wrap:wrap;margin-top:12px}
button{
  font:inherit;font-weight:600;font-size:13px;border-radius:10px;padding:9px 13px;cursor:pointer;
  border:1px solid var(--line);background:#1a2432;color:var(--text);transition:filter .15s,border-color .15s,transform .05s;
  display:inline-flex;align-items:center;justify-content:center;gap:7px;
}
button:hover{filter:brightness(1.12);border-color:#36465d}
button:active{transform:translateY(1px)}
button:disabled{opacity:.5;cursor:not-allowed;filter:none}
button.primary{background:linear-gradient(180deg,#08cf57,#00a840);border-color:#1fd56a;color:#03150a;box-shadow:0 8px 22px rgba(0,198,77,.23)}
button.ghost{background:transparent}
button.danger{color:#ffd2d2;border-color:rgba(255,95,95,.35);background:rgba(255,95,95,.08)}
button.small{padding:6px 10px;font-size:12px;border-radius:8px}
label{display:block;font-size:12.5px;color:var(--muted);margin:0 0 5px}
input[type=text],input[type=password],input[type=number],select{
  width:100%;font:inherit;font-size:14px;color:var(--text);background:#0c121a;border:1px solid var(--line);
  border-radius:10px;padding:9px 11px;outline:none;transition:border-color .15s,box-shadow .15s;min-width:0;
}
input:focus,select:focus{border-color:rgba(0,198,77,.65);box-shadow:0 0 0 3px rgba(0,198,77,.13)}
input::placeholder{color:#5f6f84}
select{appearance:none;background-image:linear-gradient(45deg,transparent 50%,#8da0b8 50%),linear-gradient(135deg,#8da0b8 50%,transparent 50%);background-position:calc(100% - 16px) 50%,calc(100% - 11px) 50%;background-size:5px 5px,5px 5px;background-repeat:no-repeat;padding-right:30px}
.field{margin-bottom:12px;min-width:0}
.row{display:grid;gap:10px}
.row.c2{grid-template-columns:1fr 1fr}
.row.c3{grid-template-columns:1fr 1fr 1fr}
.row.c4{grid-template-columns:1fr 1fr 1fr 1fr}
.inline{display:flex;gap:8px;align-items:center}
.inline > input{flex:1 1 auto}
.check{display:flex;gap:9px;align-items:flex-start;margin:7px 0 0;font-size:13px;color:#c7d3e3;cursor:pointer;line-height:1.45}
.check input{width:17px;height:17px;accent-color:var(--accent);margin:2px 0 0;flex:0 0 auto}
.check small{display:block;color:var(--muted);font-size:12px;margin-top:1px}
.section-label{font-size:11px;text-transform:uppercase;letter-spacing:.09em;color:var(--accent2);font-weight:700;margin:18px 0 10px;padding-top:15px;border-top:1px solid var(--line2)}
.section-label:first-of-type{margin-top:0;padding-top:0;border-top:0}
.hint{font-size:12px;color:var(--muted);margin:5px 0 0;line-height:1.45}
.hint.warn{color:#ffcf85}
.savebar{
  display:flex;gap:9px;align-items:center;flex-wrap:wrap;margin-top:16px;padding-top:14px;border-top:1px solid var(--line2);
}
.savebar .msg{font-size:12.5px;color:var(--muted);flex:1 1 160px;min-width:0;overflow-wrap:anywhere}
.savebar .msg.err{color:#ffb3b3}.savebar .msg.ok{color:#a7f3c4}
.savecard{padding:14px 18px}
.savecard .savebar{margin:0;padding:0;border:0}
pre#log{
  margin:0;background:#080c11;border:1px solid var(--line2);border-radius:11px;padding:11px 12px;
  font-family:var(--mono);font-size:11.5px;line-height:1.55;color:#bfd0e2;height:230px;overflow:auto;white-space:pre-wrap;
  overflow-wrap:anywhere;
}
.sep{height:1px;background:var(--line2);margin:13px 0}
footer{margin-top:22px;color:#68788d;font-size:12px;line-height:1.6;text-align:center;padding:0 8px}
.center-right{display:flex;justify-content:flex-end;gap:8px;flex-wrap:wrap}
@media (max-width:940px){.grid{grid-template-columns:1fr}.wrap{padding:18px 13px 32px}}
@media (max-width:520px){
  h1{font-size:18px}.statgrid{grid-template-columns:repeat(3,1fr)}.row.c3,.row.c4{grid-template-columns:1fr 1fr}
  .kv{grid-template-columns:112px minmax(0,1fr)}.card{padding:15px 14px}
}
</style>
</head>
<body>
<div class="wrap">
  <header class="top">
    <div class="brand">
      <a href="/" title="BambuTagger"><img class="brand-logo" src="/assets/logo.png" alt="BambuTagger" width="313" height="64"></a>
      <div class="brand-sep"></div>
      <div>
        <h1>CtLabel-BT2Wifi</h1>
        <p>Brother QL-600 (Netzwerk) → Clabel CT221B (Bluetooth) · M5Stack Atom Lite</p>
      </div>
    </div>
    <div class="pills">
      <span id="pillWifi" class="pill">WLAN …</span>
      <span id="pillBle" class="pill">Bluetooth …</span>
      <span id="pillPrinter" class="pill">Drucker …</span>
    </div>
  </header>

  <div id="apBanner" class="banner hidden">
    <b>Einrichtungsmodus:</b> Der Atom Lite stellt den Access Point <b id="apSsidTxt">CtLabel-BT2Wifi</b> bereit
    (Passwort <b id="apPassTxt">ctlabel-bt2wifi</b>, Seite <b>http://192.168.4.1/</b>). WLAN-Daten eingeben und speichern –
    danach verbindet sich das Gerät mit deinem Heim-/Werkstatt-WLAN.
  </div>

  <div class="grid">
    <!-- ================= STATUS ================= -->
    <section class="col">
      <div class="card">
        <h2><span class="dot"></span>Drucker &amp; Verbindung <span class="right" id="statUptime"></span></h2>
        <div class="kv">
          <div class="k">Bluetooth</div><div class="v"><span id="statBleState" class="state">–</span></div>
          <div class="k">CT221B</div><div class="v mono" id="statBleName">–</div>
          <div class="k">BLE-Adresse</div><div class="v mono" id="statBleAddr">–</div>
          <div class="k">Funksignal / MTU</div><div class="v" id="statBleRadio">–</div>
          <div class="k">Akku</div><div class="v" id="statBleBattery">–</div>
          <div class="k">Etikettenstatus</div><div class="v"><span id="statPrinter" class="state">–</span></div>
        </div>
        <div class="btnrow">
          <button type="button" id="btnReconnect" class="small">Verbindung neu aufbauen</button>
          <button type="button" id="btnForget" class="small ghost">BLE-Adresse vergessen</button>
        </div>
      </div>

      <div class="card">
        <h2><span class="dot"></span>QL-600-Emulation <span class="right">TCP-Port 9100</span></h2>
        <div class="kv">
          <div class="k">Virtuelles Band</div><div class="v"><span id="statTape" class="mono">–</span> <span id="statTapeLabel" style="color:var(--muted)"></span></div>
          <div class="k">Druckeradresse</div>
          <div class="v">
            <div class="address">
              <span id="statAddress" class="addr">–</span>
              <button type="button" id="btnCopy" class="small">Kopieren</button>
            </div>
          </div>
          <div class="k">TCP-Verbindung</div><div class="v" id="statClient">–</div>
          <div class="k">Letzter Druck</div><div class="v" id="statLast">–</div>
          <div class="k">Letzte Umwandlung</div><div class="v" id="statLastPage">–</div>
        </div>
        <div class="statgrid">
          <div class="stat"><div class="n" id="statJobs">0</div><div class="l">Aufträge</div></div>
          <div class="stat"><div class="n" id="statPages">0</div><div class="l">Etiketten</div></div>
          <div class="stat"><div class="n" id="statErrors">0</div><div class="l">Fehler</div></div>
        </div>
        <p class="note" id="statLastErrorWrap"><b>Letzte Meldung:</b> <span id="statLastError">–</span></p>
        <p class="note">In <b>BambuTagger / Bambuddy</b> als <b>Brother QL (Netzwerk)</b> einrichten: Adresse <code>IP:9100</code>,
          Modell <code>QL-600</code> und <b>genau das hier gewählte Band</b> (Standard: 50 mm Endlosband).</p>
      </div>

      <div class="card">
        <h2><span class="dot"></span>Testdruck &amp; Protokoll <span class="right" id="statFw"></span></h2>
        <div class="btnrow" style="margin-top:0">
          <button type="button" id="btnTest" class="primary small">Testetikett senden</button>
          <button type="button" id="btnLogRefresh" class="small ghost">Protokoll aktualisieren</button>
        </div>
        <p class="note" id="statTestMsg">Der Testdruck nutzt die gespeicherten CT221B-Einstellungen und prüft die BLE-Strecke.</p>
        <pre id="log">Lade Protokoll …</pre>
      </div>
    </section>

    <!-- ================= EINSTELLUNGEN ================= -->
    <section class="col">
      <form id="cfgForm" class="col" autocomplete="off" onsubmit="return false">
        <div class="card">
        <h2><span class="dot"></span>WLAN <span class="right" id="statHost"></span></h2>
        <div class="field">
          <label for="wifiSsid">WLAN-Name (SSID)</label>
          <div class="inline">
            <input type="text" id="wifiSsid" maxlength="32" placeholder="z. B. Werkstatt" list="wifiNets">
            <button type="button" id="btnScan" class="small">Suchen</button>
          </div>
          <datalist id="wifiNets"></datalist>
          <p class="hint" id="scanHint">2,4 GHz WLAN – der ESP32 unterstützt kein 5-GHz-Band.</p>
        </div>
        <div class="row c2">
          <div class="field">
            <label for="wifiPass">WLAN-Passwort</label>
            <input type="password" id="wifiPass" maxlength="64" placeholder="unverändert lassen" autocomplete="new-password">
          </div>
          <div class="field">
            <label for="hostname">Hostname (mDNS)</label>
            <input type="text" id="hostname" maxlength="31" placeholder="ctlabel-bt2wifi">
          </div>
        </div>
        <label class="check"><input type="checkbox" id="openNet"><span>Offenes WLAN (kein Passwort)<small>Leer lassen, um das gespeicherte Passwort zu behalten.</small></span></label>
        </div>

        <div class="card">
        <h2><span class="dot"></span>Brother QL-600 (virtuell) <span class="right">Port 9100</span></h2>
        <div class="field">
          <label for="qlTape">Virtuelles Band / Medium</label>
          <select id="qlTape">
            <option value="50">50 mm Endlosband (DK-22223) – empfohlen</option>
            <option value="54">54 mm Endlosband</option>
            <option value="38">38 mm Endlosband</option>
            <option value="29">29 mm Endlosband</option>
            <option value="12">12 mm Endlosband</option>
            <option value="62">62 mm Endlosband</option>
            <option value="62x29">62 × 29 mm Etiketten (DK-11209)</option>
            <option value="29x90">29 × 90 mm Etiketten (DK-11201)</option>
          </select>
          <p class="hint">Dieses Band meldet der Proxy als QL-600 an BambuTagger/Bambuddy. Die QL-Daten werden anschließend
            seitenverhältnistreu auf das CT221B-Etikett eingepasst (max. 48 mm Druckbreite, kein Hochskalieren).</p>
        </div>
        </div>

        <div class="card">
        <h2><span class="dot"></span>CT221B-Etikett <span class="right">Zielmedium</span></h2>
        <div class="row c3">
          <div class="field">
            <label for="rollWidthMm">Rollenbreite (mm)</label>
            <input type="number" id="rollWidthMm" min="25" max="58" step="1">
          </div>
          <div class="field">
            <label for="printWidthMm">Druckbreite (mm)</label>
            <input type="number" id="printWidthMm" min="25" max="48" step="1">
          </div>
          <div class="field">
            <label for="labelHeightMm">Etikettenhöhe (mm)</label>
            <input type="number" id="labelHeightMm" min="10" max="250" step="1">
          </div>
        </div>
        <div class="row c4">
          <div class="field">
            <label for="gapMm">Lücke (mm)</label>
            <input type="number" id="gapMm" min="0" max="10" step="1">
          </div>
          <div class="field">
            <label for="mediaMode">Medienart</label>
            <select id="mediaMode">
              <option value="0">Gap-Etiketten</option>
              <option value="1">Schwarzmarken</option>
              <option value="2">Endlos (keine Lücke)</option>
            </select>
          </div>
          <div class="field">
            <label for="density">Dichte (0–15)</label>
            <input type="number" id="density" min="0" max="15" step="1">
          </div>
          <div class="field">
            <label for="speed">Tempo (1–12)</label>
            <input type="number" id="speed" min="1" max="12" step="1">
          </div>
        </div>
        <p class="hint">Standard für 50 × 30 mm Gap-Etiketten: Rollenbreite <b>50</b>, Druckbreite <b>48</b>, Höhe <b>30</b>,
          Lücke <b>2</b>. Die Druckbreite entspricht der Bitmap-Breite in Bytes (1 Byte = 8 Punkte = 1 mm).</p>
        <div class="field" style="margin-top:12px">
          <label for="orientation">Ausrichtung (QL-Raster → Etikett)</label>
          <select id="orientation">
            <option value="0">Automatisch (BambuTagger/Bambuddy)</option>
            <option value="1">0° – unverändert wie QL-Raster</option>
            <option value="2">90° rechts (im Uhrzeigersinn)</option>
            <option value="3">90° links (gegen Uhrzeigersinn)</option>
          </select>
          <p class="hint">BambuTagger/Bambuddy dreht Etiketten, die längs zum Band laufen, um 90° nach links.
            „Automatisch“ dreht solche Seiten zurück. Wird ein Etikett trotzdem 90° nach links gedreht gedruckt,
            hier <b>90° rechts</b> wählen; für unveränderte QL-Rasterdaten <b>0°</b>.</p>
        </div>
        <div class="row c2">
          <div class="field">
            <label for="fitMode">Einpassung</label>
            <select id="fitMode">
              <option value="0">Proportional (Seitenverhältnis)</option>
              <option value="1">Etikett füllen (Breite + Höhe)</option>
            </select>
          </div>
          <div class="field">
            <label for="marginMm">Sicherheitsrand (mm)</label>
            <input type="number" id="marginMm" min="0" max="5" step="1">
          </div>
        </div>
        <p class="hint"><b>Proportional</b> passt das Motiv ohne Verzerrung ein (kleine Bänder bleiben klein).
          <b>Etikett füllen</b> nutzt die volle nutzbare Breite und Höhe und zieht das Motiv bei Bedarf auseinander –
          hilfreich, wenn ein nahezu quadratisches Motiv das Etikett breit ausfüllen soll. Der <b>Sicherheitsrand</b>
          bleibt an allen Seiten frei, damit der Inhalt nicht über die Etikettenkante hinausragt.</p>
        <label class="check"><input type="checkbox" id="sendMediaSetup"><span>Medien-Setup (<code class="inline">SIZE / GAP</code>) mitsenden<small>Wie in der Clabel-App. Bei Vorschub- oder Stauproblemen ausschalten: dann nutzt der CT221B seine zuletzt kalibrierte Etikettenlänge (Doppelklick auf die Powertaste kalibriert neu).</small></span></label>
        </div>

        <div class="card">
        <h2><span class="dot"></span>Bluetooth <span class="right">CT221B</span></h2>
        <div class="row c2">
          <div class="field">
            <label for="btName">Geräte-Namensfilter</label>
            <input type="text" id="btName" maxlength="23" placeholder="CT221B">
          </div>
          <div class="field">
            <label for="btAddr">BLE-Adresse (optional)</label>
            <input type="text" id="btAddr" maxlength="17" placeholder="automatisch" class="mono">
          </div>
        </div>
        <p class="hint">Der Atom Lite sucht selbstständig nach einem Gerät, dessen Name <code>CT221B</code> enthält (oder das den
          Clabel-BLE-Service ausstrahlt). Die gefundene Adresse wird automatisch gespeichert; mit „BLE-Adresse vergessen“ wird neu gescannt.</p>
        </div>

        <div class="card savecard">
          <div class="savebar">
            <button type="button" id="btnSave" class="primary">Speichern &amp; neu starten</button>
            <button type="button" id="btnReboot" class="small ghost">Nur neu starten</button>
            <span class="msg" id="saveMsg"></span>
          </div>
        </div>
      </form>
    </section>
  </div>

  <footer>
    Port 9100 und diese Weboberfläche haben keine Zugriffsbeschränkung – nur in einem vertrauenswürdigen LAN betreiben.
    Kein offizielles Produkt von Brother, Clabel oder M5Stack. Firmware <span id="footFw"></span>.
  </footer>
</div>

<script>
(function(){
  var cfgLoaded = false, lastStatus = null, saving = false, rebooting = false;
  var $ = function(id){ return document.getElementById(id); };
  function text(id, v){ var e=$(id); if(e) e.textContent = (v===undefined||v===null||v==='') ? '–' : String(v); }
  function setClass(el, cls){ if(!el) return; el.className = cls; }
  function fmtAgo(sec){
    if(sec===undefined || sec===null || sec<0) return 'noch nie';
    if(sec<5) return 'gerade eben';
    if(sec<60) return 'vor '+sec+' s';
    if(sec<3600) return 'vor '+Math.floor(sec/60)+' min';
    if(sec<86400) return 'vor '+Math.floor(sec/3600)+' h';
    return 'vor '+Math.floor(sec/86400)+' Tagen';
  }
  function fmtUptime(sec){
    sec = sec||0;
    var d=Math.floor(sec/86400), h=Math.floor((sec%86400)/3600), m=Math.floor((sec%3600)/60), s=sec%60;
    if(d>0) return d+' T '+h+' h';
    if(h>0) return h+' h '+m+' min';
    if(m>0) return m+' min '+s+' s';
    return s+' s';
  }
  function fmtTime(sec){
    if(!sec) return '–';
    try { return new Date(sec*1000).toLocaleString('de-DE'); } catch(e){ return '–'; }
  }
  function errText(xhr){
    try { var j=JSON.parse(xhr); return j.error || xhr; } catch(e){ return xhr || 'Unbekannter Fehler'; }
  }
  function request(path, opts){
    opts = opts || {};
    return fetch(path, opts).then(function(r){
      return r.text().then(function(t){
        if(!r.ok) throw new Error(errText(t) || ('HTTP '+r.status));
        return t;
      });
    });
  }
  function post(path, body){
    var opts = {method:'POST'};
    if(body!==undefined){
      opts.headers = {'Content-Type':'application/json'};
      opts.body = JSON.stringify(body);
    }
    return request(path, opts);
  }

  function fillForm(c){
    if(cfgLoaded) return;
    cfgLoaded = true;
    $('wifiSsid').value = c.wifiSsid || '';
    $('wifiPass').value = '';
    $('wifiPass').placeholder = c.wifiPassSet ? 'gesetzt – leer = unverändert' : 'kein Passwort gesetzt';
    $('openNet').checked = !!c.openNetwork;
    $('wifiPass').disabled = $('openNet').checked;
    $('hostname').value = c.hostname || 'ctlabel-bt2wifi';
    $('qlTape').value = c.qlTape || '50';
    $('rollWidthMm').value = c.rollWidthMm;
    $('printWidthMm').value = c.printWidthMm;
    $('labelHeightMm').value = c.labelHeightMm;
    $('gapMm').value = c.gapMm;
    $('mediaMode').value = String(c.mediaMode);
    $('density').value = c.density;
    $('speed').value = c.speed;
    $('orientation').value = String(c.orientation === undefined ? 0 : c.orientation);
    $('fitMode').value = String(c.fitMode === undefined ? 0 : c.fitMode);
    $('marginMm').value = (c.marginMm === undefined ? 1 : c.marginMm);
    $('sendMediaSetup').checked = !!c.sendMediaSetup;
    $('btName').value = c.btName || '';
    $('btAddr').value = c.btAddr || '';
  }

  function render(st){
    lastStatus = st;
    var w = st.wifi, b = st.ble, q = st.ql, t = st.test;
    // pills
    var pw = $('pillWifi');
    if(w.sta){ setClass(pw,'pill ok'); pw.textContent = 'WLAN ' + w.ip; }
    else if(w.ap){ setClass(pw,'pill warn'); pw.textContent = 'Konfig-AP ' + w.apIp; }
    else { setClass(pw,'pill err'); pw.textContent = 'Kein WLAN'; }

    var pb = $('pillBle');
    if(b.connected){ setClass(pb,'pill ok'); pb.textContent = 'CT221B verbunden'; }
    else if(b.phase===1 || b.phase===2){ setClass(pb,'pill busy'); pb.textContent = b.phase===1 ? 'BLE-Scan läuft' : 'BLE verbindet'; }
    else { setClass(pb,'pill err'); pb.textContent = 'CT221B getrennt'; }

    var pp = $('pillPrinter');
    if(q.client){ setClass(pp,'pill busy'); pp.textContent = 'Druckauftrag aktiv'; }
    else if(b.connected && b.errorText==='Bereit'){ setClass(pp,'pill ok'); pp.textContent = 'Druckbereit'; }
    else if(b.connected && b.errorText!=='Bereit'){ setClass(pp,'pill err'); pp.textContent = b.errorText; }
    else { setClass(pp,'pill err'); pp.textContent = 'Nicht druckbereit'; }

    // banner
    $('apBanner').classList.toggle('hidden', !w.ap);
    if(w.ap){ text('apSsidTxt', w.apSsid); text('apPassTxt', w.apPass); }

    // header
    text('statUptime', 'läuft seit ' + fmtUptime(st.uptime));
    text('statFw', 'v' + st.fw);
    text('statHost', st.host + '.local · ' + Math.round(st.heap/1024) + ' kB frei');

    // BLE / printer status
    var bs = $('statBleState');
    bs.textContent = b.phaseText;
    bs.className = 'state ' + (b.connected ? 'ok' : (b.phase===1||b.phase===2 ? 'busy' : 'err'));
    text('statBleName', b.connected ? (b.device || 'CT221B') : (b.device || '–'));
    text('statBleAddr', b.addr || '–');
    text('statBleRadio', b.connected ? (b.rssi + ' dBm · MTU ' + b.mtu + ' (' + Math.max(20, Math.min(244, b.mtu-3)) + ' B/Nutzlast)') : '–');
    text('statBleBattery', (b.battery>=0 ? b.battery + ' %' : 'unbekannt') + (b.ctStatusRaw>=0 ? ' · Status 0x' + ('0'+b.ctStatusRaw.toString(16).toUpperCase()).slice(-2) : ''));
    var pr = $('statPrinter');
    pr.textContent = b.connected ? b.errorText : (b.lastError || 'nicht verbunden');
    pr.className = 'state ' + (b.connected && b.errorText==='Bereit' ? 'ok' : 'err');

    // QL section
    text('statTape', q.tape);
    text('statTapeLabel', '· ' + q.tapeLabel);
    var addr = (w.sta ? w.ip : location.hostname) + ':' + q.port;
    text('statAddress', addr);
    text('statClient', q.client ? ('verbunden mit ' + (q.clientIp || 'Client')) : 'wartet auf Verbindung');
    text('statLast', q.lastPrintAgo>=0 ? (fmtAgo(q.lastPrintAgo) + ' · ' + (q.lastTape || '–')) : 'noch kein Druck');
    if(q.lastOutWidth>0){
      text('statLastPage', q.lastContentW + '×' + q.lastContentH + ' Punkte auf ' + q.lastOutWidth + '×' + q.lastOutRows + ' · Faktor ' + Number(q.lastScale).toFixed(2) + ' · Quelle ' + q.lastSrcRows + ' Zeilen');
    } else text('statLastPage', '–');
    text('statJobs', q.jobs); text('statPages', q.pages); text('statErrors', q.errors);
    var le = q.lastError || q.lastInfo || '–';
    text('statLastError', le);
    $('statLastErrorWrap').style.display = (q.lastError || q.lastInfo) ? '' : 'none';

    // test
    var btnTest = $('btnTest');
    btnTest.disabled = !!t.busy || saving || rebooting;
    btnTest.textContent = t.busy ? 'Testdruck läuft …' : 'Testetikett senden';
    var tm = $('statTestMsg');
    if(t.busy){ tm.textContent = 'Testetikett wird an den CT221B gesendet …'; tm.style.color = 'var(--blue)'; }
    else if(t.message){ tm.textContent = (t.ok ? '✓ ' : '✗ ') + t.message; tm.style.color = t.ok ? 'var(--accent2)' : 'var(--err)'; }
    else { tm.textContent = 'Der Testdruck nutzt die gespeicherten CT221B-Einstellungen und prüft die BLE-Strecke.'; tm.style.color = ''; }

    $('btnReconnect').disabled = saving || rebooting;
    $('btnForget').disabled = saving || rebooting;

    if(st.config) fillForm(st.config);
    if(saving || rebooting){
      $('btnSave').disabled = true; $('btnReboot').disabled = true;
    }
  }

  function refresh(){
    if(rebooting) return;
    request('/api/status').then(function(txt){
      try { render(JSON.parse(txt)); } catch(e){ console.error(e); }
    }).catch(function(){
      if(!rebooting){ setClass($('pillWifi'),'pill err'); $('pillWifi').textContent = 'Gerät nicht erreichbar'; }
    });
  }

  function loadLogs(){
    request('/api/logs').then(function(txt){
      var pre = $('log');
      var stick = pre.scrollTop + pre.clientHeight >= pre.scrollHeight - 40;
      pre.textContent = txt || '(leer)';
      if(stick) pre.scrollTop = pre.scrollHeight;
    }).catch(function(){});
  }

  $('btnSave').addEventListener('click', function(){
    if(saving) return;
    var open = $('openNet').checked;
    var pass = $('wifiPass').value;
    var payload = {
      wifiSsid: $('wifiSsid').value.trim(),
      openNetwork: open,
      hostname: $('hostname').value.trim().toLowerCase(),
      qlTape: $('qlTape').value,
      rollWidthMm: Number($('rollWidthMm').value),
      printWidthMm: Number($('printWidthMm').value),
      labelHeightMm: Number($('labelHeightMm').value),
      gapMm: Number($('gapMm').value),
      mediaMode: Number($('mediaMode').value),
      density: Number($('density').value),
      speed: Number($('speed').value),
      orientation: Number($('orientation').value),
      fitMode: Number($('fitMode').value),
      marginMm: Number($('marginMm').value),
      sendMediaSetup: $('sendMediaSetup').checked,
      btName: $('btName').value.trim(),
      btAddr: $('btAddr').value.trim()
    };
    if(!open && pass.length>0) payload.wifiPass = pass;
    var msg = $('saveMsg');
    msg.className = 'msg'; msg.textContent = 'Speichere …';
    $('btnSave').disabled = true;
    post('/api/config', payload).then(function(){
      saving = true; rebooting = true;
      msg.className = 'msg ok'; msg.textContent = 'Gespeichert. Der Atom Lite startet neu …';
      $('btnSave').textContent = 'Neustart läuft …';
      setTimeout(function(){ location.reload(); }, 8000);
    }).catch(function(e){
      saving = false; $('btnSave').disabled = false;
      msg.className = 'msg err'; msg.textContent = e.message || String(e);
    });
  });

  $('btnReboot').addEventListener('click', function(){
    if(!confirm('M5Stack Atom Lite wirklich neu starten?')) return;
    var msg = $('saveMsg'); var btn = $('btnReboot');
    btn.disabled = true; msg.className = 'msg'; msg.textContent = 'Neustart …';
    post('/api/reboot').then(function(){
      rebooting = true; saving = true; msg.className = 'msg ok'; msg.textContent = 'Gerät startet neu …';
      setTimeout(function(){ location.reload(); }, 7000);
    }).catch(function(e){ btn.disabled = false; msg.className = 'msg err'; msg.textContent = e.message; });
  });

  $('btnTest').addEventListener('click', function(){
    var tm = $('statTestMsg'); tm.style.color = 'var(--blue)'; tm.textContent = 'Testdruck wird angefordert …';
    $('btnTest').disabled = true;
    post('/api/test').then(function(){ setTimeout(refresh, 350); setTimeout(refresh, 2500); setTimeout(refresh, 6000); })
      .catch(function(e){ tm.style.color = 'var(--err)'; tm.textContent = e.message || String(e); $('btnTest').disabled = false; });
  });

  $('btnReconnect').addEventListener('click', function(){
    var e = $('btnReconnect'); e.disabled = true;
    post('/api/ble/reconnect').then(function(){ setTimeout(refresh, 300); setTimeout(refresh, 2000); setTimeout(refresh, 6000); setTimeout(refresh, 9000); })
      .catch(function(err){ alert(err.message || err); e.disabled = false; });
  });

  $('btnForget').addEventListener('click', function(){
    if(!confirm('Gespeicherte BLE-Adresse löschen und den CT221B neu suchen?')) return;
    post('/api/ble/forget').then(function(){ setTimeout(refresh, 300); setTimeout(refresh, 2500); setTimeout(refresh, 7000); })
      .catch(function(err){ alert(err.message || err); });
  });

  $('btnScan').addEventListener('click', function(){
    var btn = $('btnScan'), hint = $('scanHint');
    btn.disabled = true; btn.textContent = 'Suche …'; hint.className = 'hint'; hint.textContent = 'WLAN-Netze werden gescannt (ca. 3–5 s) …';
    request('/api/scan/wifi').then(function(txt){
      var list = JSON.parse(txt); var dl = $('wifiNets'); dl.innerHTML = '';
      list.forEach(function(n){
        var o = document.createElement('option'); o.value = n.ssid; o.label = n.ssid + '  (' + n.rssi + ' dBm' + (n.enc ? ', verschlüsselt' : ', offen') + ')'; dl.appendChild(o);
      });
      hint.textContent = list.length ? (list.length + ' Netzwerke gefunden – Namen aus der Liste wählen oder eintippen.') : 'Keine WLAN-Netzwerke gefunden.';
    }).catch(function(e){ hint.className = 'hint warn'; hint.textContent = 'Scan fehlgeschlagen: ' + (e.message || e); })
      .finally(function(){ btn.disabled = false; btn.textContent = 'Suchen'; });
  });

  $('openNet').addEventListener('change', function(){
    var open = this.checked; $('wifiPass').disabled = open;
    if(open) $('wifiPass').value = '';
  });

  $('btnCopy').addEventListener('click', function(){
    var t = $('statAddress').textContent, b = this;
    function done(ok){ b.textContent = ok ? 'Kopiert ✓' : 'Kopieren fehlgeschlagen'; setTimeout(function(){ b.textContent = 'Kopieren'; }, 1600); }
    if(navigator.clipboard && navigator.clipboard.writeText){ navigator.clipboard.writeText(t).then(function(){done(true);}, function(){done(false);}); }
    else done(false);
  });

  $('btnLogRefresh').addEventListener('click', loadLogs);
  $('hostname').addEventListener('blur', function(){ this.value = this.value.trim().toLowerCase(); });

  refresh(); loadLogs();
  setInterval(refresh, 2000);
  setInterval(function(){ if(!document.hidden) loadLogs(); }, 3500);
})();
</script>
</body>
</html>
)CTHTML";
