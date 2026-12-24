#pragma once
#include <pgmspace.h>

static const char INDEX_HTML[] PROGMEM = R"RAWHTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Writing Glove V1</title>
<style>
:root{
  --bg:#0d141c;--panel:#15202b;--panel2:#1b2937;--border:#293c4f;
  --text:#eef4f8;--muted:#9fb1c2;--accent:#f0b44b;--accent2:#3ec6ff;
  --ok:#34d399;--warn:#fbbf24;--err:#f87171;--purple:#a78bfa;
}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:14px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
header{background:linear-gradient(135deg,#132231,#1b3145);border-bottom:1px solid var(--border);padding:14px 18px;position:sticky;top:0;z-index:20}
.head-wrap{max-width:1280px;margin:auto;display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:10px}
.brand h1{margin:0;font-size:18px;letter-spacing:.3px}
.brand .sub{font-size:12px;color:var(--muted)}
.pill-row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
.pill{padding:4px 10px;border-radius:999px;font-size:12px;font-weight:600;border:1px solid var(--border);background:var(--panel)}
.pill.ok{color:var(--ok);border-color:rgba(52,211,153,.35);background:rgba(52,211,153,.1)}
.pill.warn{color:var(--warn);border-color:rgba(251,191,36,.35);background:rgba(251,191,36,.1)}
.pill.err{color:var(--err);border-color:rgba(248,113,113,.35);background:rgba(248,113,113,.1)}
.pill.info{color:var(--accent2);border-color:rgba(62,198,255,.35);background:rgba(62,198,255,.1)}
main{max-width:1280px;margin:auto;padding:14px;display:grid;gap:14px}
.grid-2{display:grid;grid-template-columns:repeat(auto-fit,minmax(320px,1fr));gap:14px}
.grid-4{display:grid;grid-template-columns:repeat(auto-fit,minmax(160px,1fr));gap:10px}
.grid-3{display:grid;grid-template-columns:repeat(auto-fit,minmax(115px,1fr));gap:10px}
.card{background:var(--panel);border:1px solid var(--border);border-radius:12px;padding:14px}
.card h2{margin:0 0 10px;font-size:15px;color:var(--accent);display:flex;justify-content:space-between;align-items:center;gap:8px}
.stat{background:var(--panel2);border:1px solid var(--border);border-radius:10px;padding:10px 12px}
.stat .k{font-size:11px;text-transform:uppercase;letter-spacing:.5px;color:var(--muted)}
.stat .v{font-size:20px;font-weight:700;margin-top:3px;font-variant-numeric:tabular-nums}
.stat .s{font-size:11px;color:var(--muted);margin-top:2px}
.btn-row{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}
button,.btn{cursor:pointer;border:1px solid var(--border);border-radius:8px;padding:9px 13px;font-weight:600;font-size:13px;background:var(--panel2);color:var(--text);transition:.12s}
button:hover,.btn:hover{border-color:var(--accent2);transform:translateY(-1px)}
button:active{transform:none}
button:disabled{opacity:.45;cursor:not-allowed;transform:none}
select{padding:7px 10px;border-radius:8px;border:1px solid var(--border);background:#0b1118;color:var(--text);font-size:13px}
.diag-steps{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:8px;margin-top:10px}
.step-item{display:flex;justify-content:space-between;align-items:center;padding:7px 10px;background:var(--panel2);border:1px solid var(--border);border-radius:8px;font-size:12px}
button.pri{background:var(--accent);color:#131b24;border-color:var(--accent)}
button.rec{background:#16a34a;color:#fff;border-color:#22c55e}
button.stop{background:#dc2626;color:#fff;border-color:#ef4444}
button.sec{background:#1d4ed8;color:#fff;border-color:#3b82f6}
button.sm{padding:6px 10px;font-size:12px}
.bar-wrap{height:10px;background:#0a1017;border-radius:999px;overflow:hidden;border:1px solid var(--border);margin-top:6px}
.bar-fill{height:100%;width:0%;background:linear-gradient(90deg,var(--accent2),var(--ok));transition:width .08s linear}
canvas{width:100%;display:block;background:#0b1118;border:1px solid var(--border);border-radius:8px}
.chart-box{margin-top:10px}
.chart-label{display:flex;justify-content:space-between;font-size:11px;color:var(--muted);margin-bottom:4px}
.act-banner{padding:12px 14px;border-radius:10px;font-weight:700;font-size:16px;border:1px solid var(--border);background:var(--panel2);display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:8px}
.act-0{color:var(--muted)}
.act-1{color:var(--warn);border-color:rgba(251,191,36,.45);background:rgba(251,191,36,.08)}
.act-2{color:var(--accent2);border-color:rgba(62,198,255,.45);background:rgba(62,198,255,.08)}
.act-3{color:var(--ok);border-color:rgba(52,211,153,.5);background:rgba(52,211,153,.12)}
.note{font-size:12px;color:var(--muted);background:rgba(255,255,255,.03);border-left:3px solid var(--accent2);padding:8px 10px;border-radius:4px;margin-top:8px}
.warn-note{border-left-color:var(--warn);color:#f3d27a;background:rgba(251,191,36,.06)}
.form-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:8px;margin-top:8px}
label{display:block;font-size:11px;color:var(--muted)}
input[type=number]{width:100%;margin-top:3px;padding:6px 8px;border-radius:6px;border:1px solid var(--border);background:#0b1118;color:var(--text);font-size:13px}
table{width:100%;border-collapse:collapse;margin-top:8px;font-size:13px}
th,td{padding:8px 6px;border-bottom:1px solid var(--border);text-align:left}
th{color:var(--muted);font-size:11px;text-transform:uppercase}
pre{background:#090f15;border:1px solid var(--border);border-radius:8px;padding:10px;overflow:auto;max-height:260px;font-size:12px;margin:8px 0 0;white-space:pre}
.steps{margin:6px 0;padding-left:18px;color:var(--muted);font-size:13px}
.steps li{margin:4px 0}
.hide{display:none}
.flex-between{display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:8px}
@media(max-width:600px){
  header{padding:10px 12px}
  main{padding:10px}
  .stat .v{font-size:17px}
}
</style>
</head>
<body>
<header>
  <div class="head-wrap">
    <div class="brand">
      <h1>Smart Writing Glove V1</h1>
      <div class="sub">Local ESP32 Telemetry &amp; Data Acquisition · Wi-Fi AP: <span id="hSsid">SmartGlove</span> (<span id="hIp">192.168.4.1</span>)</div>
    </div>
    <div class="pill-row">
      <span class="pill warn" id="pLink">Connecting...</span>
      <span class="pill" id="pMpu">MPU: --</span>
      <span class="pill" id="pSd">SD: --</span>
      <span class="pill" id="pRec">REC: OFF</span>
    </div>
  </div>
</header>

<main>
  <!-- System Overview & Primary Controls -->
  <section class="card">
    <h2>
      <span>System Overview &amp; Primary Controls</span>
      <span style="font-size:12px;color:var(--muted);font-weight:500">OLED Page <span id="oledPage">1</span>/5 · Last key: <span id="lastKey">-</span></span>
    </h2>
    <div class="grid-4">
      <div class="stat"><div class="k">ESP32 Link</div><div class="v" id="sConn">--</div><div class="s" id="sClients">Clients: --</div></div>
      <div class="stat"><div class="k">MPU6500 IMU</div><div class="v" id="sMpu">--</div><div class="s" id="sMpuMeta">Addr: --</div></div>
      <div class="stat"><div class="k">MicroSD Storage</div><div class="v" id="sSd">--</div><div class="s" id="sSdMeta">Saved: --</div></div>
      <div class="stat"><div class="k">Session Duration</div><div class="v" id="sDur">00:00</div><div class="s" id="sSess">Session: None</div></div>
    </div>
    <div class="note" id="sysMsg">Initializing dashboard...</div>
    <div class="btn-row">
      <button class="rec" id="btnStart" onclick="cmd('start')">Start Recording (A)</button>
      <button class="stop" id="btnStop" onclick="cmd('stop')">Stop Recording (B)</button>
      <button class="pri" id="btnSave" onclick="cmd('save')">Save Session (1)</button>
      <button id="btnNew" onclick="cmd('new')">New Session</button>
      <button class="sec" onclick="cmd('calib_gyro')">Calibrate Sensors (C)</button>
      <button onclick="clearVis()">Clear Dashboard Vis</button>
      <button onclick="cmd('oled_prev')">Prev OLED (3)</button>
      <button onclick="cmd('oled_next')">Next OLED (2)</button>
      <button onclick="cmd('oled_home')">OLED Home (0)</button>
      <button class="sm" id="btnRetrySd" onclick="retrySdInit()" style="display:none">Retry MicroSD</button>
    </div>
  </section>

  <!-- Writing Activity & Timeline -->
  <section class="card">
    <h2>
      <span>Writing Activity Classification</span>
      <span style="font-size:12px;color:var(--muted);font-weight:500">Recording Duration: <strong id="actDur">00:00</strong> (<span id="actSamples">0</span> rows)</span>
    </h2>
    <div class="act-banner act-0" id="actBanner">
      <span id="actLabel">Idle</span>
      <span style="font-size:12px;font-weight:500">
        Touch1: <b id="bT1">OFF</b> · Touch2: <b id="bT2">OFF</b> · Grip: <b id="bGrip">NO</b>
      </span>
    </div>
    <div class="chart-box">
      <div class="chart-label">
        <span>Pressure &amp; Movement Activity Timeline (last 20 s)</span>
        <span>Cyan: Max Pressure % · Amber: Motion Index · Shaded: Writing Possible</span>
      </div>
      <canvas id="timelineChart" height="125"></canvas>
    </div>
    <div class="note">
      Finger pressure alone is classified as <strong>Finger pressure detected</strong>, never confirmed writing. <strong>Possible writing activity</strong> requires simultaneous finger pressure and hand movement above configurable hysteresis thresholds.
    </div>
    <details style="margin-top:10px">
      <summary style="cursor:pointer;color:var(--accent2);font-weight:600">Configurable Activity Thresholds &amp; Hysteresis</summary>
      <div class="form-grid">
        <label>Pressure On (%)<input type="number" step="0.5" id="thPOn"></label>
        <label>Pressure Off (%)<input type="number" step="0.5" id="thPOff"></label>
        <label>Gyro On (dps)<input type="number" step="0.5" id="thGOn"></label>
        <label>Gyro Off (dps)<input type="number" step="0.5" id="thGOff"></label>
        <label>Dyn Acc On (g)<input type="number" step="0.01" id="thAOn"></label>
        <label>Dyn Acc Off (g)<input type="number" step="0.01" id="thAOff"></label>
        <label>Move Hold (ms)<input type="number" step="50" id="thHold"></label>
      </div>
      <div class="btn-row">
        <button class="pri sm" onclick="saveThresholds()">Save Thresholds to ESP32</button>
        <button class="sm" onclick="loadThresholdsToForm()">Reload Current</button>
      </div>
    </details>
  </section>

  <!-- Live Finger Pressure & Hand Movement -->
  <div class="grid-2">
    <section class="card">
      <h2><span>Live Finger Pressure (FSR1 &amp; FSR2)</span><span class="pill" id="gripPill">No Grip</span></h2>
      <div class="grid-2" style="grid-template-columns:1fr 1fr;gap:10px">
        <div class="stat">
          <div class="k">FSR1 Thumb</div>
          <div class="v"><span id="f1Pct">0.0</span>%</div>
          <div class="s">Raw ADC: <span id="f1Raw">0</span> / 4095 · <span id="t1State">No touch</span></div>
          <div class="bar-wrap"><div class="bar-fill" id="f1Bar"></div></div>
        </div>
        <div class="stat">
          <div class="k">FSR2 Index Finger</div>
          <div class="v"><span id="f2Pct">0.0</span>%</div>
          <div class="s">Raw ADC: <span id="f2Raw">0</span> / 4095 · <span id="t2State">No touch</span></div>
          <div class="bar-wrap"><div class="bar-fill" id="f2Bar"></div></div>
        </div>
      </div>
      <div class="chart-box">
        <div class="chart-label"><span>Real-Time Pressure (%)</span><span>Green: FSR1 Thumb · Cyan: FSR2 Index</span></div>
        <canvas id="pressureChart" height="140"></canvas>
      </div>
      <div class="note">
        Pressures are shown as <strong>calibrated relative %</strong> (0% = no-pressure baseline, 100% = comfortable reference grip), not absolute Newton/gram force.
      </div>
    </section>

    <section class="card">
      <h2><span>Live Hand Movement &amp; Orientation</span><span style="font-size:12px;color:var(--muted)">Temp: <strong id="tempVal">--</strong> °C</span></h2>
      <div class="grid-3">
        <div class="stat"><div class="k">Accel X</div><div class="v" id="ax">--</div><div class="s">g</div></div>
        <div class="stat"><div class="k">Accel Y</div><div class="v" id="ay">--</div><div class="s">g</div></div>
        <div class="stat"><div class="k">Accel Z</div><div class="v" id="az">--</div><div class="s">g</div></div>
        <div class="stat"><div class="k">Gyro X</div><div class="v" id="gx">--</div><div class="s">dps</div></div>
        <div class="stat"><div class="k">Gyro Y</div><div class="v" id="gy">--</div><div class="s">dps</div></div>
        <div class="stat"><div class="k">Gyro Z</div><div class="v" id="gz">--</div><div class="s">dps</div></div>
        <div class="stat"><div class="k">Roll (Fused)</div><div class="v" id="roll">--</div><div class="s">deg</div></div>
        <div class="stat"><div class="k">Pitch (Fused)</div><div class="v" id="pitch">--</div><div class="s">deg</div></div>
        <div class="stat"><div class="k">Rel Yaw*</div><div class="v" id="yaw">--</div><div class="s" style="color:var(--warn)">Drifts (no mag)</div></div>
      </div>
      <div class="chart-box">
        <div class="chart-label"><span>Accelerometer (g)</span><span>Red: X · Green: Y · Cyan: Z</span></div>
        <canvas id="accelChart" height="105"></canvas>
      </div>
      <div class="chart-box">
        <div class="chart-label"><span>Gyroscope (dps)</span><span>Red: X · Green: Y · Cyan: Z</span></div>
        <canvas id="gyroChart" height="105"></canvas>
      </div>
    </section>
  </div>

  <!-- Orientation Visualization & Sensor Calibration -->
  <div class="grid-2">
    <section class="card">
      <h2><span>Orientation Visualization &amp; Relative Estimate</span></h2>
      <div class="grid-2" style="grid-template-columns:1fr 1fr;gap:10px">
        <div>
          <div class="chart-label"><span>Hand Attitude (Roll / Pitch / Rel Yaw)</span></div>
          <canvas id="orientCanvas" height="175"></canvas>
        </div>
        <div>
          <div class="chart-label"><span>Experimental Relative Motion Trail</span></div>
          <canvas id="trailCanvas" height="175"></canvas>
        </div>
      </div>
      <div class="note warn-note">
        <strong>Hardware Limitation Notice:</strong> No optical sensor, GPS, or magnetometer is fitted. Relative yaw integrates Gyro Z and drifts over time. The motion trail is an experimental uncalibrated relative angular-velocity estimate only—it does NOT track true X/Y pen coordinates or reconstruct written letters.
      </div>
    </section>

    <section class="card">
      <h2><span>Sensor Calibration (Persistent Preferences)</span><span class="pill" id="calBadge">Idle</span></h2>
      <ol class="steps">
        <li><strong>Gyroscope Bias:</strong> Lay glove hand flat &amp; stationary on desk, then click <em>Calibrate Gyro Bias</em> (or press keypad <strong>C</strong>).</li>
        <li><strong>FSR Zero Baseline:</strong> Remove all finger pressure from FSR1 &amp; FSR2, then click <em>Set FSR Zero Baseline</em>.</li>
        <li><strong>FSR Reference Grip:</strong> Hold a pen with your comfortable writing grip, then click <em>Set FSR Reference Grip</em>.</li>
      </ol>
      <div class="btn-row">
        <button class="sec" onclick="cmd('calib_gyro')">1. Calibrate Gyro Bias</button>
        <button onclick="cmd('calib_fsr_zero')">2. Set FSR Zero</button>
        <button onclick="cmd('calib_fsr_ref')">3. Set FSR Ref Grip</button>
        <button class="sm" onclick="cmd('calib_reset')">Reset Defaults</button>
      </div>
      <div class="grid-3" style="margin-top:10px">
        <div class="stat"><div class="k">Gyro Cal</div><div class="v" id="cGyro" style="font-size:15px">--</div></div>
        <div class="stat"><div class="k">FSR1 Zero/Ref</div><div class="v" id="cF1" style="font-size:15px">--</div></div>
        <div class="stat"><div class="k">FSR2 Zero/Ref</div><div class="v" id="cF2" style="font-size:15px">--</div></div>
      </div>
      <div class="note" id="calMsg">Loading calibration state...</div>
    </section>
  </div>

  <!-- MicroSD Card Diagnostics & Sensor Recording Verification -->
  <section class="card" id="sdDiagSection">
    <h2>
      <span>MicroSD Card Diagnostics &amp; Verification</span>
      <span class="pill" id="sdDiagPill">Idle</span>
    </h2>
    <div class="grid-4">
      <div class="stat"><div class="k">Card Detection</div><div class="v" id="sdDet">--</div><div class="s">SPI CS33 / SCK18 / MISO19 / MOSI23</div></div>
      <div class="stat"><div class="k">Initialization</div><div class="v" id="sdInit">--</div><div class="s">Card Type: <strong id="sdType">--</strong></div></div>
      <div class="stat"><div class="k">Total Capacity</div><div class="v" id="sdTotal">--</div><div class="s">Available: <strong id="sdAvail">--</strong></div></div>
      <div class="stat">
        <div class="k">Used Storage (<span id="sdUsage">0.0%</span>)</div>
        <div class="v" id="sdUsed">--</div>
        <div class="bar-wrap"><div class="bar-fill" id="sdUsageBar"></div></div>
      </div>
      <div class="stat"><div class="k">Saved Sessions</div><div class="v" id="sdSessCnt">--</div><div class="s">Valid CSV recordings</div></div>
      <div class="stat"><div class="k">Last Successful Write</div><div class="v" id="sdLastWr" style="font-size:14px">--</div><div class="s" id="sdLastWrAge">--</div></div>
      <div class="stat"><div class="k">Last Successful Read</div><div class="v" id="sdLastRd" style="font-size:14px">--</div><div class="s" id="sdLastRdAge">--</div></div>
      <div class="stat"><div class="k">Error Details</div><div class="v" id="sdErrDet" style="font-size:14px">--</div><div class="s">Live hardware status</div></div>
    </div>

    <div class="btn-row" style="align-items:center">
      <button class="pri" id="btnSdTest" onclick="runSdTest()">Test MicroSD Card</button>
      <button id="btnSdRefresh" onclick="refreshSdInfo()">Refresh Storage Information</button>
      <button class="sec" id="btnSdRetry" onclick="retrySdInit()">Retry SD Initialization</button>
      <button onclick="viewSavedFiles()">View Saved Files</button>
      <select id="sdDlSelect" aria-label="Select saved recording"><option value="">No saved files</option></select>
      <button onclick="downloadSelectedRecording()">Download Saved Recordings</button>
    </div>

    <div class="grid-2" style="margin-top:12px">
      <div class="stat">
        <div class="flex-between">
          <div class="k">MicroSD Read / Write Verification</div>
          <span class="pill" id="sdTestVerdict">Not Run</span>
        </div>
        <div class="s" style="margin-top:6px">
          Temp File: <strong id="dsTmp">--</strong> · Write: <strong id="dsWrMs">--</strong> · Read: <strong id="dsRdMs">--</strong> · Bytes: <strong id="dsBytes">--</strong>
        </div>
        <div class="diag-steps">
          <div class="step-item"><span>1. Card Initialized</span><span class="pill" id="dsInit">--</span></div>
          <div class="step-item"><span>2. Filesystem &amp; Free Space</span><span class="pill" id="dsFs">--</span></div>
          <div class="step-item"><span>3. Unique Temp File Created</span><span class="pill" id="dsCreate">--</span></div>
          <div class="step-item"><span>4. Known Test Data Written</span><span class="pill" id="dsWrite">--</span></div>
          <div class="step-item"><span>5. Flush &amp; Close</span><span class="pill" id="dsFlush">--</span></div>
          <div class="step-item"><span>6. Reopen for Reading</span><span class="pill" id="dsReopen">--</span></div>
          <div class="step-item"><span>7. Read Stored Data</span><span class="pill" id="dsRead">--</span></div>
          <div class="step-item"><span>8. Data Compare Match</span><span class="pill" id="dsCmp">--</span></div>
          <div class="step-item"><span>9. Temp File Deleted</span><span class="pill" id="dsDel">--</span></div>
        </div>
        <div class="note" id="dsErrNote">Click <strong>Test MicroSD Card</strong> while not recording to verify genuine write, read, and cleanup without touching existing sessions.</div>
      </div>

      <div class="stat">
        <div class="flex-between">
          <div class="k">Real Sensor Test Recording (10 Seconds)</div>
          <span class="pill" id="trVerdict">Not Run</span>
        </div>
        <div class="btn-row">
          <button class="rec" id="btnTestRec" onclick="runTestRecording()">Test Recording (10s Real Sensors)</button>
          <a class="btn sm hide" id="trDlLink" href="#" download>Download Verified CSV</a>
        </div>
        <div class="grid-2" style="grid-template-columns:1fr 1fr;gap:8px;margin-top:10px">
          <div><div class="k">Diagnostic File</div><div class="v" id="trFile" style="font-size:15px">--</div></div>
          <div><div class="k">File Size</div><div class="v" id="trSize" style="font-size:15px">--</div></div>
          <div><div class="k">Verified Valid Samples</div><div class="v" id="trSamples" style="font-size:15px">--</div></div>
          <div><div class="k">Duration &amp; IMU</div><div class="v" id="trDur" style="font-size:15px">--</div></div>
        </div>
        <div class="note" id="trNote">Records 10 s of live MPU6500 and FSR readings into a unique diagnostic CSV, closes safely, reopens, and verifies sample integrity.</div>
      </div>
    </div>
  </section>

  <!-- Saved Sessions Manager -->
  <section class="card" id="sessionsSection">
    <div class="flex-between">
      <h2 style="margin:0"><span>Saved Recording Sessions (MicroSD CSV)</span></h2>
      <button class="sm" onclick="loadSessions()">Refresh Session List</button>
    </div>
    <table>
      <thead><tr><th>File Name</th><th>Type</th><th>Size</th><th>Actions</th></tr></thead>
      <tbody id="sessBody"><tr><td colspan="4" style="color:var(--muted)">Loading sessions...</td></tr></tbody>
    </table>
    <div id="previewBox" class="hide" style="margin-top:10px">
      <div class="flex-between">
        <strong id="previewTitle">Preview</strong>
        <button class="sm" onclick="document.getElementById('previewBox').classList.add('hide')">Close Preview</button>
      </div>
      <pre id="previewContent"></pre>
    </div>
  </section>
</main>

<script>
const MAX_PTS = 130;
const hist = {
  f1: [], f2: [],
  ax: [], ay: [], az: [],
  gx: [], gy: [], gz: [],
  act: [], pMax: [], mIdx: [],
  trail: []
};
let threshInit = false;
let latestD = null;
let savedFileList = [];
let sdPollTimer = null;
let trailX = 0, trailY = 0;

function fmtBytes(b){
  if (!b || b <= 0) return '0 B';
  if (b < 1024) return b + ' B';
  if (b < 1048576) return (b / 1024).toFixed(1) + ' KB';
  if (b < 1073741824) return (b / 1048576).toFixed(2) + ' MB';
  return (b / 1073741824).toFixed(2) + ' GB';
}

function fmtAge(upMs, opMs){
  if (!opMs) return 'No operation recorded yet';
  const sec = Math.max(0, Math.floor((upMs - opMs) / 1000));
  if (sec < 60) return sec + ' s ago';
  const min = Math.floor(sec / 60);
  if (min < 60) return min + ' min ago';
  return Math.floor(min / 60) + ' hr ago';
}

function setStepPill(id, val){
  if (val === 1) setPill(id, 'PASS', 'ok');
  else if (val === -1) setPill(id, 'FAIL', 'err');
  else setPill(id, '--', '');
}

function fmtDur(ms){
  const s = Math.floor((ms || 0) / 1000);
  const m = Math.floor(s / 60);
  const r = s % 60;
  return String(m).padStart(2,'0') + ':' + String(r).padStart(2,'0');
}

function pushHist(arr, v){
  arr.push(v);
  if (arr.length > MAX_PTS) arr.shift();
}

function sizeCanvas(cv){
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  const w = cv.clientWidth || 300;
  const h = parseInt(cv.getAttribute('height'), 10) || 120;
  if (cv.width !== Math.floor(w * dpr) || cv.height !== Math.floor(h * dpr)) {
    cv.width = Math.floor(w * dpr);
    cv.height = Math.floor(h * dpr);
  }
  const ctx = cv.getContext('2d');
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  return {ctx, w, h};
}

function drawMultiLine(canvasId, series, minY, maxY){
  const cv = document.getElementById(canvasId);
  if (!cv) return;
  const {ctx, w, h} = sizeCanvas(cv);
  ctx.clearRect(0, 0, w, h);

  // Horizontal grid lines
  ctx.strokeStyle = '#1e2c3a';
  ctx.lineWidth = 1;
  for (let i = 1; i <= 3; i++){
    const y = (h * i) / 4;
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
  }
  if (minY < 0 && maxY > 0){
    const zy = h - ((0 - minY) / (maxY - minY)) * h;
    ctx.strokeStyle = '#334b63';
    ctx.beginPath(); ctx.moveTo(0, zy); ctx.lineTo(w, zy); ctx.stroke();
  }

  for (const s of series){
    const arr = s.data;
    if (arr.length < 2) continue;
    ctx.strokeStyle = s.color;
    ctx.lineWidth = 1.8;
    ctx.beginPath();
    for (let i = 0; i < arr.length; i++){
      const x = (i / (MAX_PTS - 1)) * w;
      const clamped = Math.max(minY, Math.min(maxY, arr[i]));
      const y = h - ((clamped - minY) / (maxY - minY)) * (h - 8) - 4;
      if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
    }
    ctx.stroke();
  }
}

function drawTimeline(){
  const cv = document.getElementById('timelineChart');
  if (!cv) return;
  const {ctx, w, h} = sizeCanvas(cv);
  ctx.clearRect(0, 0, w, h);

  const n = hist.act.length;
  if (n > 1){
    const barW = w / (MAX_PTS - 1);
    for (let i = 0; i < n; i++){
      const a = hist.act[i];
      if (a === 3) ctx.fillStyle = 'rgba(52,211,153,0.18)';
      else if (a === 1) ctx.fillStyle = 'rgba(251,191,36,0.12)';
      else if (a === 2) ctx.fillStyle = 'rgba(62,198,255,0.12)';
      else continue;
      const x = (i / (MAX_PTS - 1)) * w;
      ctx.fillRect(x, 0, barW + 1, h);
    }
  }

  const drawTrace = (arr, color) => {
    if (arr.length < 2) return;
    ctx.strokeStyle = color;
    ctx.lineWidth = 2;
    ctx.beginPath();
    for (let i = 0; i < arr.length; i++){
      const x = (i / (MAX_PTS - 1)) * w;
      const y = h - (Math.max(0, Math.min(100, arr[i])) / 100) * (h - 10) - 5;
      if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
    }
    ctx.stroke();
  };
  drawTrace(hist.pMax, '#3ec6ff');
  drawTrace(hist.mIdx, '#fbbf24');
}

function drawOrientation(d){
  const cv = document.getElementById('orientCanvas');
  if (!cv || !d) return;
  const {ctx, w, h} = sizeCanvas(cv);
  ctx.clearRect(0, 0, w, h);

  const cx = w * 0.34, cy = h * 0.5, r = Math.min(w * 0.28, h * 0.40);
  ctx.save();
  ctx.beginPath(); ctx.arc(cx, cy, r, 0, Math.PI * 2); ctx.clip();
  ctx.translate(cx, cy);
  ctx.rotate((-d.roll * Math.PI) / 180);
  const pShift = Math.max(-r, Math.min(r, (d.pitch / 60) * r));
  ctx.fillStyle = '#1b3d5c'; ctx.fillRect(-r * 2, -r * 2, r * 4, r * 2 + pShift);
  ctx.fillStyle = '#3b2c1d'; ctx.fillRect(-r * 2, pShift, r * 4, r * 2);
  ctx.strokeStyle = '#eef4f8'; ctx.lineWidth = 1.5;
  ctx.beginPath(); ctx.moveTo(-r, pShift); ctx.lineTo(r, pShift); ctx.stroke();
  ctx.restore();

  ctx.strokeStyle = '#3ec6ff'; ctx.lineWidth = 2;
  ctx.beginPath(); ctx.arc(cx, cy, r, 0, Math.PI * 2); ctx.stroke();
  ctx.fillStyle = '#f0b44b';
  ctx.fillRect(cx - 8, cy - 1, 16, 2);

  // Relative yaw dial on right side
  const yx = w * 0.78, yy = h * 0.5, yr = Math.min(w * 0.16, h * 0.34);
  ctx.strokeStyle = '#2f455a'; ctx.lineWidth = 2;
  ctx.beginPath(); ctx.arc(yx, yy, yr, 0, Math.PI * 2); ctx.stroke();
  const rad = ((d.yaw - 90) * Math.PI) / 180;
  ctx.strokeStyle = '#fbbf24'; ctx.lineWidth = 2.5;
  ctx.beginPath(); ctx.moveTo(yx, yy);
  ctx.lineTo(yx + Math.cos(rad) * (yr - 4), yy + Math.sin(rad) * (yr - 4));
  ctx.stroke();
  ctx.fillStyle = '#9fb1c2'; ctx.font = '11px sans-serif'; ctx.textAlign = 'center';
  ctx.fillText('Rel Yaw*', yx, yy + yr + 15);
}

function drawTrail(){
  const cv = document.getElementById('trailCanvas');
  if (!cv) return;
  const {ctx, w, h} = sizeCanvas(cv);
  ctx.clearRect(0, 0, w, h);

  ctx.strokeStyle = '#1e2c3a'; ctx.lineWidth = 1;
  ctx.beginPath(); ctx.moveTo(w/2, 0); ctx.lineTo(w/2, h); ctx.moveTo(0, h/2); ctx.lineTo(w, h/2); ctx.stroke();

  if (hist.trail.length > 1){
    for (let i = 1; i < hist.trail.length; i++){
      const p0 = hist.trail[i - 1], p1 = hist.trail[i];
      ctx.strokeStyle = p1.w ? '#34d399' : '#3ec6ff';
      ctx.lineWidth = p1.w ? 2.4 : 1.3;
      ctx.beginPath();
      ctx.moveTo(w/2 + p0.x, h/2 + p0.y);
      ctx.lineTo(w/2 + p1.x, h/2 + p1.y);
      ctx.stroke();
    }
  }
  ctx.fillStyle = '#9fb1c2'; ctx.font = '10px sans-serif';
  ctx.fillText('Estimate only (not X/Y pen coords)', 8, h - 8);
}

function setPill(id, text, cls){
  const el = document.getElementById(id);
  el.textContent = text;
  el.className = 'pill ' + (cls || '');
}

async function cmd(action){
  try {
    const r = await fetch('/api/cmd?action=' + encodeURIComponent(action), {method:'POST'});
    const res = await r.json();
    document.getElementById('sysMsg').textContent = res.message || 'Done';
    if (action === 'save' || action === 'new' || action === 'stop') {
      loadSessions();
      loadSdStatus();
    }
  } catch (e) {
    document.getElementById('sysMsg').textContent = 'Command failed: ESP32 unreachable';
  }
}

async function sdPost(url){
  try {
    const r = await fetch(url, {method:'POST'});
    const res = await r.json();
    document.getElementById('sysMsg').textContent = res.message || 'Done';
    await loadSdStatus();
    if (!res.ok) return false;
    return true;
  } catch (e) {
    document.getElementById('sysMsg').textContent = 'MicroSD request failed: ESP32 unreachable';
    return false;
  }
}

async function runSdTest(){
  if (await sdPost('/api/sd/test')) scheduleSdWatch();
}

async function refreshSdInfo(){
  await sdPost('/api/sd/refresh');
  loadSessions();
}

async function retrySdInit(){
  await sdPost('/api/sd/retry');
  loadSessions();
}

async function runTestRecording(){
  if (await sdPost('/api/sd/test_rec')) scheduleSdWatch();
}

function scheduleSdWatch(){
  if (sdPollTimer) clearTimeout(sdPollTimer);
  const tick = async () => {
    const s = await loadSdStatus();
    if (s && (s.diagRunning || s.testRecRunning)) {
      sdPollTimer = setTimeout(tick, 320);
    } else {
      sdPollTimer = null;
      loadSessions();
    }
  };
  sdPollTimer = setTimeout(tick, 280);
}

async function viewSavedFiles(){
  await loadSessions();
  const sec = document.getElementById('sessionsSection');
  if (sec) sec.scrollIntoView({behavior:'smooth'});
  if (savedFileList.length) {
    previewCsv(savedFileList[0].name);
  }
}

function downloadSelectedRecording(){
  const sel = document.getElementById('sdDlSelect');
  const fname = (sel && sel.value) ? sel.value : (savedFileList.length ? savedFileList[0].name : '');
  if (!fname) {
    document.getElementById('sysMsg').textContent = 'No saved CSV recordings available to download';
    return;
  }
  const a = document.createElement('a');
  a.href = '/download?file=' + encodeURIComponent(fname);
  a.download = fname;
  document.body.appendChild(a);
  a.click();
  document.body.removeChild(a);
  setTimeout(loadSdStatus, 500);
}

async function loadSdStatus(){
  try {
    const r = await fetch('/api/sd/status', {cache:'no-store'});
    if (!r.ok) return null;
    const s = await r.json();
    renderSdStatus(s);
    return s;
  } catch (e) {
    return null;
  }
}

function renderSdStatus(s){
  document.getElementById('sdDet').textContent = s.cardDetected ? 'Detected' : 'Not Detected';
  document.getElementById('sdInit').textContent = s.initialized ? 'Initialized' : 'Failed / Not Ready';
  document.getElementById('sdType').textContent = s.cardType;
  document.getElementById('sdTotal').textContent = s.initialized ? fmtBytes(s.totalBytes) : '--';
  document.getElementById('sdAvail').textContent = s.initialized ? fmtBytes(s.availBytes) : '--';
  document.getElementById('sdUsed').textContent = s.initialized ? fmtBytes(s.usedBytes) : '--';
  document.getElementById('sdUsage').textContent = s.initialized ? (s.usagePct.toFixed(1) + '%') : '--';
  document.getElementById('sdUsageBar').style.width = s.initialized ? Math.min(100, s.usagePct) + '%' : '0%';
  document.getElementById('sdSessCnt').textContent = s.savedSessions;
  document.getElementById('sdLastWr').textContent = s.lastWriteOp;
  document.getElementById('sdLastWrAge').textContent = fmtAge(s.uptimeMs, s.lastWriteMs);
  document.getElementById('sdLastRd').textContent = s.lastReadOp;
  document.getElementById('sdLastRdAge').textContent = fmtAge(s.uptimeMs, s.lastReadMs);
  document.getElementById('sdErrDet').textContent = s.errorDetail;

  if (s.diagRunning) setPill('sdDiagPill', 'Diagnostic Running...', 'info');
  else if (s.testRecRunning) setPill('sdDiagPill', 'Test Recording (' + Math.ceil(s.testRemMs / 1000) + 's)', 'info');
  else if (s.recording) setPill('sdDiagPill', 'Recording Active (Tests Locked)', 'warn');
  else if (s.initialized) setPill('sdDiagPill', 'MicroSD Ready', 'ok');
  else setPill('sdDiagPill', 'MicroSD Unavailable', 'err');

  // Diagnostic test panel
  const dg = s.diag;
  if (!dg.hasRun) setPill('sdTestVerdict', 'Not Run', '');
  else if (dg.running) setPill('sdTestVerdict', 'Running...', 'info');
  else setPill('sdTestVerdict', dg.passed ? 'MICROSD TEST PASSED' : 'MICROSD TEST FAILED', dg.passed ? 'ok' : 'err');

  setStepPill('dsInit', dg.steps.init);
  setStepPill('dsFs', dg.steps.fs);
  setStepPill('dsCreate', dg.steps.create);
  setStepPill('dsWrite', dg.steps.write);
  setStepPill('dsFlush', dg.steps.flush);
  setStepPill('dsReopen', dg.steps.reopen);
  setStepPill('dsRead', dg.steps.read);
  setStepPill('dsCmp', dg.steps.compare);
  setStepPill('dsDel', dg.steps.delete);

  document.getElementById('dsTmp').textContent = dg.tempFile || '--';
  document.getElementById('dsWrMs').textContent = dg.writeUs ? ((dg.writeUs / 1000).toFixed(2) + ' ms') : '--';
  document.getElementById('dsRdMs').textContent = dg.readUs ? ((dg.readUs / 1000).toFixed(2) + ' ms') : '--';
  document.getElementById('dsBytes').textContent = dg.bytesExp ? (dg.bytesRd + ' / ' + dg.bytesExp + ' B') : '--';
  if (dg.hasRun) {
    document.getElementById('dsErrNote').textContent = dg.running
      ? 'Executing real SPI write, read, compare, and temp-file cleanup...'
      : (dg.passed ? ('All 9 diagnostic checks passed. Verified ' + dg.bytesRd + ' bytes cleanly.')
                   : ('Failure detail: ' + dg.error));
  }

  // Test recording (10s) panel
  const tr = s.testRec;
  if (!tr.hasRun) setPill('trVerdict', 'Not Run', '');
  else if (tr.running) setPill('trVerdict', 'Recording (' + Math.ceil(s.testRemMs / 1000) + 's left)', 'info');
  else setPill('trVerdict', tr.passed ? 'VERIFIED PASS' : 'FAILED', tr.passed ? 'ok' : 'err');

  document.getElementById('trFile').textContent = tr.fileName || '--';
  document.getElementById('trSize').textContent = tr.fileSize ? fmtBytes(tr.fileSize) + ' (' + tr.fileSize + ' B)' : '--';
  document.getElementById('trSamples').textContent = tr.hasRun && !tr.running ? tr.validSamples : '--';
  document.getElementById('trDur').textContent = tr.hasRun && !tr.running
    ? ((tr.durationMs / 1000).toFixed(2) + ' s · MPU ' + (tr.mpuObserved ? 'OK' : 'Offline'))
    : '--';
  const dl = document.getElementById('trDlLink');
  if (tr.hasRun && !tr.running && tr.passed && tr.fileName) {
    dl.href = '/download?file=' + encodeURIComponent(tr.fileName);
    dl.download = tr.fileName;
    dl.classList.remove('hide');
  } else {
    dl.classList.add('hide');
  }
  if (tr.hasRun) {
    document.getElementById('trNote').textContent = tr.running
      ? ('Recording real MPU6500 & FSR readings into ' + tr.fileName + '...')
      : (tr.passed ? tr.summary : ('Test recording error: ' + tr.error));
  }
}

async function clearVis(){
  hist.f1.length = hist.f2.length = 0;
  hist.ax.length = hist.ay.length = hist.az.length = 0;
  hist.gx.length = hist.gy.length = hist.gz.length = 0;
  hist.act.length = hist.pMax.length = hist.mIdx.length = 0;
  hist.trail.length = 0;
  trailX = 0; trailY = 0;
  drawMultiLine('pressureChart', [], 0, 100);
  drawMultiLine('accelChart', [], -2, 2);
  drawMultiLine('gyroChart', [], -250, 250);
  drawTimeline();
  drawTrail();
  await cmd('clear_vis');
}

function populateThresholds(d){
  document.getElementById('thPOn').value = d.pOn;
  document.getElementById('thPOff').value = d.pOff;
  document.getElementById('thGOn').value = d.gOn;
  document.getElementById('thGOff').value = d.gOff;
  document.getElementById('thAOn').value = d.aOn;
  document.getElementById('thAOff').value = d.aOff;
  document.getElementById('thHold').value = d.holdMs;
}

function loadThresholdsToForm(){ if (latestD) populateThresholds(latestD); }

async function saveThresholds(){
  const p = new URLSearchParams({
    pOn: document.getElementById('thPOn').value,
    pOff: document.getElementById('thPOff').value,
    gOn: document.getElementById('thGOn').value,
    gOff: document.getElementById('thGOff').value,
    aOn: document.getElementById('thAOn').value,
    aOff: document.getElementById('thAOff').value,
    holdMs: document.getElementById('thHold').value
  });
  try {
    const r = await fetch('/api/thresholds?' + p.toString(), {method:'POST'});
    const res = await r.json();
    document.getElementById('sysMsg').textContent = res.message;
  } catch (e) {
    document.getElementById('sysMsg').textContent = 'Failed saving thresholds';
  }
}

async function loadSessions(){
  try {
    const r = await fetch('/api/sessions');
    const arr = await r.json();
    const tb = document.getElementById('sessBody');
    const sel = document.getElementById('sdDlSelect');
    tb.innerHTML = '';
    if (!arr.length){
      savedFileList = [];
      tb.innerHTML = '<tr><td colspan="4" style="color:var(--muted)">No CSV recordings found on MicroSD.</td></tr>';
      if (sel) sel.innerHTML = '<option value="">No saved files</option>';
      return;
    }
    arr.sort((a,b) => b.name.localeCompare(a.name));
    savedFileList = arr;
    if (sel) {
      const prevVal = sel.value;
      sel.innerHTML = '';
      for (const f of arr) {
        const opt = document.createElement('option');
        opt.value = f.name;
        opt.textContent = f.name + ' (' + fmtBytes(f.size) + ')';
        sel.appendChild(opt);
      }
      if (prevVal && arr.some(x => x.name === prevVal)) sel.value = prevVal;
    }
    for (const f of arr){
      const tr = document.createElement('tr');
      const kb = fmtBytes(f.size);
      const badge = f.kind === 'diag' ? '<span class="pill info">Diag Test</span>' : '<span class="pill">Session</span>';
      tr.innerHTML = '<td><strong>' + f.name + '</strong></td><td>' + badge + '</td><td>' + kb + '</td>' +
        '<td><button class="sm" onclick="previewCsv(\'' + f.name + '\')">View</button> ' +
        '<a class="btn sm" style="text-decoration:none;display:inline-block" href="/download?file=' + encodeURIComponent(f.name) + '" download="' + f.name + '" onclick="setTimeout(loadSdStatus,500)">Download CSV</a></td>';
      tb.appendChild(tr);
    }
  } catch (e) {}
}

async function previewCsv(name){
  try {
    const r = await fetch('/api/preview?file=' + encodeURIComponent(name));
    if (!r.ok) return;
    const txt = await r.text();
    const bytes = r.headers.get('X-File-Bytes') || '?';
    const trunc = r.headers.get('X-Preview-Truncated') === '1';
    document.getElementById('previewTitle').textContent =
      name + ' (' + bytes + ' bytes)' + (trunc ? ' — showing first 45 rows' : '');
    document.getElementById('previewContent').textContent = txt;
    document.getElementById('previewBox').classList.remove('hide');
    loadSdStatus();
  } catch (e) {}
}

function updateUI(d){
  latestD = d;
  if (!threshInit){ populateThresholds(d); threshInit = true; }

  document.getElementById('hSsid').textContent = d.ssid;
  document.getElementById('hIp').textContent = d.ip;
  setPill('pLink', 'ESP32 Connected', 'ok');
  setPill('pMpu', d.mpu ? ('MPU: OK ' + d.mpuAddr) : 'MPU: ERROR', d.mpu ? 'ok' : 'err');
  setPill('pSd', d.sd ? 'SD: READY' : 'SD: ERROR', d.sd ? 'ok' : 'err');
  setPill('pRec', d.recording ? 'REC: ON' : 'REC: OFF', d.recording ? 'ok' : 'warn');

  document.getElementById('sConn').textContent = 'Online';
  document.getElementById('sClients').textContent = 'Wi-Fi clients: ' + d.clients;
  document.getElementById('sMpu').textContent = d.mpu ? 'Connected' : 'Error';
  document.getElementById('sMpuMeta').textContent = d.mpu ? (d.mpuAddr + ' · ID ' + d.mpuWho) : ('Errors: ' + d.mpuErr);
  document.getElementById('sSd').textContent = d.sd ? 'Ready' : 'Unavailable';
  document.getElementById('sSdMeta').textContent = d.sd ? ('Saved: ' + d.savedCount + ' CSV') : d.sdErr;
  document.getElementById('btnRetrySd').style.display = d.sd ? 'none' : 'inline-block';

  const busyRec = d.recording || d.testRec;
  const busyAny = busyRec || d.diagRun;
  document.getElementById('btnStart').disabled = busyAny;
  document.getElementById('btnNew').disabled = busyAny;
  document.getElementById('btnStop').disabled = !busyRec;
  document.getElementById('btnSave').disabled = d.diagRun;
  document.getElementById('btnSdTest').disabled = busyAny;
  document.getElementById('btnSdRetry').disabled = busyAny;
  document.getElementById('btnTestRec').disabled = busyAny || !d.sd;
  if ((d.diagRun || d.testRec) && !sdPollTimer) scheduleSdWatch();

  document.getElementById('sDur').textContent = fmtDur(d.durMs);
  document.getElementById('sSess').textContent = 'Session: ' + d.session;
  document.getElementById('oledPage').textContent = d.oledPage;
  document.getElementById('lastKey').textContent = d.key;
  document.getElementById('sysMsg').textContent = d.message;

  // Pressure
  document.getElementById('f1Pct').textContent = d.f1Pct.toFixed(1);
  document.getElementById('f2Pct').textContent = d.f2Pct.toFixed(1);
  document.getElementById('f1Raw').textContent = d.f1;
  document.getElementById('f2Raw').textContent = d.f2;
  document.getElementById('f1Bar').style.width = d.f1Pct + '%';
  document.getElementById('f2Bar').style.width = d.f2Pct + '%';
  document.getElementById('t1State').textContent = d.t1 ? 'Touch detected' : 'No touch';
  document.getElementById('t2State').textContent = d.t2 ? 'Touch detected' : 'No touch';
  setPill('gripPill', d.grip ? 'Writing Grip Detected' : ((d.t1 || d.t2) ? 'Single Touch' : 'No Grip'),
          d.grip ? 'ok' : ((d.t1 || d.t2) ? 'warn' : ''));

  // Motion & Orientation
  document.getElementById('ax').textContent = d.mpu ? d.ax.toFixed(3) : '--';
  document.getElementById('ay').textContent = d.mpu ? d.ay.toFixed(3) : '--';
  document.getElementById('az').textContent = d.mpu ? d.az.toFixed(3) : '--';
  document.getElementById('gx').textContent = d.mpu ? d.gx.toFixed(1) : '--';
  document.getElementById('gy').textContent = d.mpu ? d.gy.toFixed(1) : '--';
  document.getElementById('gz').textContent = d.mpu ? d.gz.toFixed(1) : '--';
  document.getElementById('roll').textContent = d.mpu ? d.roll.toFixed(1) : '--';
  document.getElementById('pitch').textContent = d.mpu ? d.pitch.toFixed(1) : '--';
  document.getElementById('yaw').textContent = d.mpu ? d.yaw.toFixed(1) : '--';
  document.getElementById('tempVal').textContent = d.mpu ? d.temp.toFixed(1) : '--';

  // Activity
  const ban = document.getElementById('actBanner');
  ban.className = 'act-banner act-' + d.actCode;
  document.getElementById('actLabel').textContent = d.act;
  document.getElementById('bT1').textContent = d.t1 ? 'ON' : 'OFF';
  document.getElementById('bT2').textContent = d.t2 ? 'ON' : 'OFF';
  document.getElementById('bGrip').textContent = d.grip ? 'YES' : 'NO';
  document.getElementById('actDur').textContent = fmtDur(d.durMs);
  document.getElementById('actSamples').textContent = d.samples;

  // Calibration
  setPill('calBadge', d.calActive ? ('Running: ' + d.calTask) : (d.calOk ? 'Ready' : 'Retry Needed'),
          d.calActive ? 'info' : (d.calOk ? 'ok' : 'warn'));
  document.getElementById('cGyro').textContent = d.gCal ? 'Calibrated' : 'Default';
  document.getElementById('cF1').textContent = d.f1Zero + ' / ' + d.f1Ref + (d.f1Cal ? ' *' : '');
  document.getElementById('cF2').textContent = d.f2Zero + ' / ' + d.f2Ref + (d.f2Cal ? ' *' : '');
  document.getElementById('calMsg').textContent = d.calMsg;

  // History updates (~6.5 Hz)
  pushHist(hist.f1, d.f1Pct);
  pushHist(hist.f2, d.f2Pct);
  pushHist(hist.ax, d.ax);
  pushHist(hist.ay, d.ay);
  pushHist(hist.az, d.az);
  pushHist(hist.gx, d.gx);
  pushHist(hist.gy, d.gy);
  pushHist(hist.gz, d.gz);
  pushHist(hist.act, d.actCode);
  pushHist(hist.pMax, Math.max(d.f1Pct, d.f2Pct));
  pushHist(hist.mIdx, Math.min(100, d.gMag * 1.2 + d.dAcc * 100));

  if (d.mpu && (d.actCode === 2 || d.actCode === 3)){
    trailX = Math.max(-75, Math.min(75, trailX + d.gz * 0.04));
    trailY = Math.max(-75, Math.min(75, trailY - d.gy * 0.04));
    pushHist(hist.trail, {x: trailX, y: trailY, w: d.actCode === 3});
  }

  drawMultiLine('pressureChart', [{data:hist.f1,color:'#34d399'},{data:hist.f2,color:'#3ec6ff'}], 0, 100);
  drawMultiLine('accelChart', [{data:hist.ax,color:'#f87171'},{data:hist.ay,color:'#34d399'},{data:hist.az,color:'#3ec6ff'}], -2, 2);
  drawMultiLine('gyroChart', [{data:hist.gx,color:'#f87171'},{data:hist.gy,color:'#34d399'},{data:hist.gz,color:'#3ec6ff'}], -250, 250);
  drawTimeline();
  drawOrientation(d);
  drawTrail();
}

async function pollLoop(){
  const ctrl = new AbortController();
  const tid = setTimeout(() => ctrl.abort(), 1800);
  try {
    const r = await fetch('/api/status', {signal: ctrl.signal, cache:'no-store'});
    if (r.ok){
      const d = await r.json();
      updateUI(d);
    }
  } catch (e) {
    setPill('pLink', 'Connection Lost', 'err');
    document.getElementById('sConn').textContent = 'Offline';
  } finally {
    clearTimeout(tid);
    setTimeout(pollLoop, 150);
  }
}

loadSessions();
loadSdStatus();
setInterval(() => { if (!latestD || (!latestD.recording && !latestD.diagRun)) { loadSessions(); loadSdStatus(); } }, 15000);
pollLoop();
</script>
</body>
</html>)RAWHTML";
