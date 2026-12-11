#if HLR_ENABLE_WIFI_TELEMETRY
extern bool gyroAvailable;
extern double gyroRateDps;
float captured_distance_mm(uint8_t i, uint32_t &stamp);
// Read-only dashboard. Network activity runs outside the motion control loop.
static WebServer telemetryServer(80);
static portMUX_TYPE telemetryMux = portMUX_INITIALIZER_UNLOCKED;
static portMUX_TYPE rearMux = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t rearRise = 0, rearWidth = 0, rearStamp = 0;
static volatile bool rearHigh = false;
static bool telemetryRunning = false, telemetryDone = false;
static uint32_t telemetryStartMs = 0, telemetryFinalMs = 0;
struct DashboardSample {
  float front, left, right, back, yaw, target, rate, bias;
  int state, pwm, turns, direction, object;
  bool gyroOk, pending, guard, running, done;
  uint32_t elapsed, stamp;
};
static DashboardSample dashboard = {-1,-1,-1,-1};
void IRAM_ATTR telemetry_rear_edge() {
  uint32_t now = micros();
  bool high = digitalRead(PWM_DIST_BACK);
  portENTER_CRITICAL_ISR(&rearMux);
  if (high) { rearRise = now; rearHigh = true; }
  else if (rearHigh) { rearWidth = now - rearRise; rearStamp = now; rearHigh = false; }
  portEXIT_CRITICAL_ISR(&rearMux);
}
static float telemetry_rear_mm() {
  portENTER_CRITICAL(&rearMux);
  uint32_t w = rearWidth, t = rearStamp;
  portEXIT_CRITICAL(&rearMux);
  if (!t || (uint32_t)(micros()-t)>100000UL || w<1000 || w>1850) return -1;
  float d = (w-1000)*2.0f;
  return d<=1300 ? d : -1;
}
void telemetry_snapshot() {
  static uint32_t last = 0;
  uint32_t now = millis();
  if (now-last<150) return;
  last=now;
  uint32_t stamp;
  DashboardSample v;
  v.front=captured_distance_mm(0,stamp); v.left=captured_distance_mm(1,stamp);
  v.right=captured_distance_mm(2,stamp); v.back=telemetry_rear_mm();
  v.yaw=gz; v.target=cornerViewActive ? cornerViewHeading : current_angle_gyro; v.rate=gyroRateDps; v.bias=drifts_z;
  v.object=read_digital_distance();
  v.state=(int)currentState; v.pwm=motor_command; v.turns=turn_count; v.direction=turn_direction;
  v.gyroOk=gyroAvailable; v.pending=cornerPending || cornerViewActive; v.guard=inner_guard_active;
  v.stamp=now;
  portENTER_CRITICAL(&telemetryMux);
  v.running=telemetryRunning; v.done=telemetryDone;
  v.elapsed=telemetryDone ? telemetryFinalMs : (telemetryRunning ? now-telemetryStartMs : 0);
  dashboard=v;
  portEXIT_CRITICAL(&telemetryMux);
}
void telemetry_started() {
  const uint32_t now = millis();
  portENTER_CRITICAL(&telemetryMux);
  telemetryRunning=true; telemetryDone=false; telemetryStartMs=now; telemetryFinalMs=0;
  dashboard.running=true; dashboard.done=false; dashboard.elapsed=0;
  portEXIT_CRITICAL(&telemetryMux);
}
void telemetry_finished() {
  const uint32_t now = millis();
  portENTER_CRITICAL(&telemetryMux);
  if (telemetryRunning && !telemetryDone) telemetryFinalMs=now-telemetryStartMs;
  telemetryRunning=false; telemetryDone=true;
  dashboard.running=false; dashboard.done=true; dashboard.elapsed=telemetryFinalMs;
  dashboard.pwm=0; dashboard.state=(int)PARK;
  portEXIT_CRITICAL(&telemetryMux);
}
static const char DASHBOARD_HTML[] PROGMEM = R"HTML(<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1"><title>HyperLine FE</title><style>
*{box-sizing:border-box}body{margin:0;background:#0b1018;color:#e4eaf2;font:15px system-ui,sans-serif}header{display:flex;align-items:center;justify-content:space-between;padding:12px 20px;border-bottom:1px solid #263345}h1{font-size:19px;margin:0}small,.label{color:#92a5bb}main{display:grid;grid-template-columns:1.15fr 1fr 1fr;gap:12px;padding:12px;max-width:1200px;margin:auto}.panel{background:#131d2b;border:1px solid #263345;border-radius:12px;padding:13px}h2{font-size:13px;letter-spacing:1px;color:#92a5bb;margin:0 0 12px}.sensorgrid{display:grid;grid-template-columns:1fr 1fr 1fr;grid-template-rows:auto auto auto;gap:8px;text-align:center;align-items:center}.sensor{background:#1c2a3b;padding:8px 2px;border-radius:7px}.sensor b{display:block;font-size:22px;color:#6dd9f8}.robot{height:70px;border:2px solid #6dd9f8;border-radius:13px;display:grid;place-items:center;color:#6dd9f8}.metric{display:flex;justify-content:space-between;align-items:baseline;padding:7px 0;border-bottom:1px solid #263345}.metric b{font-size:21px;font-variant-numeric:tabular-nums}.state{font-size:23px;font-weight:700;color:#6dd9f8;overflow-wrap:anywhere;margin-bottom:8px}.muted{color:#92a5bb;font-size:12px}#link{font-size:12px} @media(max-width:620px) and (orientation:portrait){main{grid-template-columns:1fr}} @media(max-height:400px) and (orientation:landscape){header{padding:6px 12px}main{padding:6px;gap:6px}.panel{padding:8px}.metric{padding:4px 0}.robot{height:45px}.sensor{padding:4px 2px}}
</style></head><body><header><h1>HYPERLINE <small> / FE TELEMETRY</small></h1><span id="link">Connecting</span></header><main><section class="panel"><h2>DISTANCE · MM</h2><div class="sensorgrid"><div></div><div class="sensor">FRONT<b id="front">—</b></div><div></div><div class="sensor">LEFT<b id="left">—</b></div><div class="robot">▲</div><div class="sensor">RIGHT<b id="right">—</b></div><div></div><div class="sensor">BACK<b id="back">—</b></div></div><div class="metric">D9 Object<b id="object">—</b></div><p class="muted">— = out of range / unavailable</p></section><section class="panel"><h2>GYROSCOPE</h2><div class="metric">Heading<b id="yaw">—</b></div><div class="metric">Target<b id="target">—</b></div><div class="metric">Error<b id="err">—</b></div><div class="metric">Yaw rate<b id="rate">—</b></div><div class="metric">Bias<b id="bias">—</b></div></section><section class="panel"><h2>ROBOT STATUS</h2><div class="state" id="state">WAITING</div><div class="metric">Motor PWM<b id="pwm">—</b></div><div class="metric">Turns<b id="turns">—</b></div><div class="metric">Direction<b id="direction">—</b></div><div class="metric">Run time<b id="elapsed">0.0 s</b></div><p class="muted" id="flags"></p></section></main><script>
function put(id,v){var el=document.getElementById(id);if(el)el.textContent=v;}
function fmt(n,d,u){return typeof n==='number'&&isFinite(n)?n.toFixed(d)+u:'--';}
function render(d){
 put('link',d.age>1000?'Snapshot idle':'LIVE');
 ['front','left','right','back'].forEach(function(k){put(k,typeof d[k]==='number'&&d[k]>=0?Math.round(d[k]):'--');});
 ['yaw','target','err','rate','bias'].forEach(function(k){put(k,d.gyroOk?fmt(d[k],k==='bias'?4:1,k==='rate'||k==='bias'?' deg/s':' deg'):'--');});
 put('state',d.done?'FINISHED':!d.running?'WAITING':(['PID','FOLLOW CUBE','AVOID CUBE','AFTER CUBE','PARK'][d.state]||'UNKNOWN'));
 put('object',d.object===1?'1 / DETECTED':'0 / CLEAR');put('pwm',d.pwm);put('turns',d.turns);put('direction',d.direction===1?'CW':d.direction===-1?'CCW':'--');put('elapsed',(d.elapsed/1000).toFixed(1)+' s');put('flags',(d.pending?'Corner pending / ':'')+(d.guard?'Guard active / ':'')+(d.gyroOk?'Gyro OK':'Gyro not ready'));
}
function poll(){var x=new XMLHttpRequest();x.open('GET','/data?t='+Date.now(),true);x.timeout=2000;
 x.onload=function(){try{if(x.status!==200)throw new Error('HTTP '+x.status);render(JSON.parse(x.responseText));}catch(e){put('link','Data error: '+e.message);}setTimeout(poll,250);};
 x.onerror=x.ontimeout=function(){put('link','Data endpoint unavailable');setTimeout(poll,500);};x.send();}
poll();</script></body></html>)HTML";
static void telemetry_data() {
  DashboardSample v;
  const uint32_t now = millis();
  portENTER_CRITICAL(&telemetryMux);
  v=dashboard;
  v.running=telemetryRunning; v.done=telemetryDone;
  v.elapsed=telemetryDone ? telemetryFinalMs : (telemetryRunning ? now-telemetryStartMs : 0);
  portEXIT_CRITICAL(&telemetryMux);
  // JSON does not permit NaN or Infinity. Keep sensor/status data readable even if gyro fails.
  if (!isfinite(v.yaw) || !isfinite(v.target) || !isfinite(v.rate) || !isfinite(v.bias) || !isfinite(v.target-v.yaw)) {
    v.gyroOk=false; v.yaw=0; v.target=0; v.rate=0; v.bias=0;
  }
  if (!isfinite(v.front)) v.front=-1;
  if (!isfinite(v.left)) v.left=-1;
  if (!isfinite(v.right)) v.right=-1;
  if (!isfinite(v.back)) v.back=-1;
  char json[700];
  snprintf(json,sizeof(json),"{\"front\":%.1f,\"left\":%.1f,\"right\":%.1f,\"back\":%.1f,\"yaw\":%.3f,\"target\":%.3f,\"err\":%.3f,\"rate\":%.4f,\"bias\":%.6f,\"state\":%d,\"pwm\":%d,\"turns\":%d,\"direction\":%d,\"object\":%d,\"gyroOk\":%s,\"pending\":%s,\"guard\":%s,\"running\":%s,\"done\":%s,\"elapsed\":%lu,\"age\":%lu}",v.front,v.left,v.right,v.back,v.yaw,v.target,v.target-v.yaw,v.rate,v.bias,v.state,v.pwm,v.turns,v.direction,v.object,v.gyroOk?"true":"false",v.pending?"true":"false",v.guard?"true":"false",v.running?"true":"false",v.done?"true":"false",(unsigned long)v.elapsed,(unsigned long)(millis()-v.stamp));
  telemetryServer.sendHeader("Cache-Control","no-store"); telemetryServer.send(200,"application/json",json);
}
static void telemetry_task(void*) {
  telemetryServer.on("/",HTTP_GET,[]{telemetryServer.sendHeader("Cache-Control","no-store"); telemetryServer.send_P(200,"text/html; charset=utf-8",DASHBOARD_HTML);});
  telemetryServer.on("/data",HTTP_GET,telemetry_data); telemetryServer.begin();
  for(;;){telemetryServer.handleClient();vTaskDelay(pdMS_TO_TICKS(10));}
}
void telemetry_setup() {
  attachInterrupt(digitalPinToInterrupt(PWM_DIST_BACK),telemetry_rear_edge,CHANGE);
  WiFi.mode(WIFI_AP);
  if(!WiFi.softAP("HyperLine","HyperLine-FE")) return;
  xTaskCreatePinnedToCore(telemetry_task,"HLR telemetry",6144,nullptr,1,nullptr,0);
}
#else
void telemetry_setup() {}
void telemetry_snapshot() {}
void telemetry_started() {}
void telemetry_finished() {}
#endif
