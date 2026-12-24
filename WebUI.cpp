#include "WebUI.h"
#include "Config.h"
#include "Sensors.h"
#include "Storage.h"
#include <WiFi.h>
#include <WebServer.h>

WebServer server(80);
static bool wifiReady = false;
extern SensorData sensor;
extern String statusMessage;
extern String lastKey;

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1"><title>Smart Writing Glove</title>
<style>body{font-family:Arial;margin:0;background:#101820;color:#f3f5f7}header{padding:18px;background:#182b3a}main{padding:14px;max-width:900px;margin:auto}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(145px,1fr));gap:10px}.card{background:#203746;border-radius:12px;padding:14px}.v{font-size:25px;font-weight:bold;margin-top:8px}button{border:0;border-radius:8px;padding:12px 15px;margin:5px;background:#e4b363;color:#15202b;font-weight:bold}a{color:#f2c879}.muted{color:#b9c5ce}li{margin:8px}</style></head><body>
<header><h2>Smart Writing Glove</h2><div class="muted">ESP32 local dashboard · SmartGlove</div></header><main>
<div class="grid">
<div class="card">Accelerometer X <div class="v" id="ax">--</div><small>g</small></div><div class="card">Accelerometer Y<div class="v" id="ay">--</div><small>g</small></div><div class="card">Accelerometer Z<div class="v" id="az">--</div><small>g</small></div>
<div class="card">Gyroscope X<div class="v" id="gx">--</div><small>dps</small></div><div class="card">Gyroscope Y<div class="v" id="gy">--</div><small>dps</small></div><div class="card">Gyroscope Z<div class="v" id="gz">--</div><small>dps</small></div>
<div class="card">FSR 1<div class="v" id="f1">--</div></div><div class="card">FSR 2<div class="v" id="f2">--</div></div><div class="card">Temperature<div class="v" id="temp">--</div><small>°C</small></div>
</div><div class="card" style="margin-top:12px"><b>Device status:</b> <span id="mpu">--</span> · <b>Recording:</b> <span id="rec">--</span><p id="msg" class="muted">Connecting...</p>
<button onclick="post('/api/start')">Start recording</button><button onclick="post('/api/stop')">Stop recording</button><button onclick="post('/api/new')">New session</button><button onclick="post('/api/mark')">Save marker</button></div>
<div class="card" style="margin-top:12px"><h3>Saved sessions (MicroSD)</h3><button onclick="sessions()">Refresh sessions</button><ul id="files"></ul></div>
<p class="muted">Connect to the SmartGlove Wi-Fi hotspot. This dashboard works locally; it does not require internet. MPU6500 does not provide GPS latitude/longitude.</p></main>
<script>
async function post(p){let r=await fetch(p,{method:'POST'});let t=await r.text();document.getElementById('msg').textContent=t;refresh();sessions()}
async function refresh(){try{let d=await (await fetch('/api/status')).json();['ax','ay','az','gx','gy','gz','f1','f2','temp'].forEach(k=>document.getElementById(k).textContent=d[k]);document.getElementById('mpu').textContent=d.mpu?'Connected':'Not detected';document.getElementById('rec').textContent=d.recording?'ON':'OFF';document.getElementById('msg').textContent=d.message+' | Last key: '+d.key}catch(e){document.getElementById('msg').textContent='Connection lost'}}
async function sessions(){try{let a=await (await fetch('/api/sessions')).json();let ul=document.getElementById('files');ul.innerHTML='';a.forEach(n=>{let li=document.createElement('li');let x=document.createElement('a');x.href='/download?file='+encodeURIComponent(n);x.textContent='Download '+n;x.download=n;li.appendChild(x);ul.appendChild(li)});if(!a.length)ul.textContent='No saved CSV sessions found.'}catch(e){}}
setInterval(refresh,700);setInterval(sessions,5000);refresh();sessions();
</script></body></html>
)HTML";

static void sendStatus(){
  String j="{";
  j += "\"mpu\":" + String(sensor.mpuOK?"true":"false");
  j += ",\"recording\":" + String(isRecording()?"true":"false");
  j += ",\"ax\":"+String(sensor.ax,3)+",\"ay\":"+String(sensor.ay,3)+",\"az\":"+String(sensor.az,3);
  j += ",\"gx\":"+String(sensor.gx,2)+",\"gy\":"+String(sensor.gy,2)+",\"gz\":"+String(sensor.gz,2);
  j += ",\"f1\":"+String(sensor.fsr1)+",\"f2\":"+String(sensor.fsr2)+",\"temp\":"+String(sensor.temperature,1);
  String msg=statusMessage; msg.replace("\\","\\\\"); msg.replace("\"","\\\"");
  j += ",\"message\":\""+msg+"\",\"key\":\""+lastKey+"\"}";
  server.send(200,"application/json",j);
}
void initWeb(){
  WiFi.mode(WIFI_AP);
  wifiReady = WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);
  server.on("/",HTTP_GET,[]{server.send_P(200,"text/html",INDEX_HTML);});
  server.on("/api/status",HTTP_GET,sendStatus);
  server.on("/api/sessions",HTTP_GET,[]{server.send(200,"application/json",sessionListJson());});
  server.on("/api/start",HTTP_POST,[]{startRecording();server.send(200,"text/plain",isRecording()?"Recording started":"Could not start: check MicroSD");});
  server.on("/api/stop",HTTP_POST,[]{stopRecording();server.send(200,"text/plain","Recording stopped");});
  server.on("/api/new",HTTP_POST,[]{newSession();server.send(200,"text/plain",storageReady()?"New CSV session created":"MicroSD unavailable");});
  server.on("/api/mark",HTTP_POST,[]{saveMarker("WEB_MARK");server.send(200,"text/plain","Marker saved if MicroSD is ready");});
  server.on("/download",HTTP_GET,[]{if(!server.hasArg("file") || !sendSessionFile(server.arg("file"))) server.send(404,"text/plain","File not found or invalid name");});
  server.onNotFound([]{server.send(404,"text/plain","Not found");});
  server.begin();
  Serial.print("WiFi AP status: "); Serial.println(wifiReady ? "CONNECTED" : "ERROR");
  Serial.print("WiFi AP IP: "); Serial.println(WiFi.softAPIP());
}
bool isWifiReady(){ return wifiReady; }
String getWifiIP(){ return wifiReady ? WiFi.softAPIP().toString() : String("0.0.0.0"); }
void webLoop(){server.handleClient();}
