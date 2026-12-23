#include <WiFi.h>
#include <WebServer.h>

// ================= ตั้งค่า WiFi =================
const char* ssid = "Pendulum_Drive_AP"; // ชื่อ WiFi ที่ ESP32 ปล่อยออกมา
const char* password = "";              // เว้นว่างไว้เพื่อให้เชื่อมต่อได้ทันที

// ================= กำหนดขา GPIO =================
const int HALL_PIN = 27;  // ขารับสัญญาณ Hall Sensor (Active LOW)
const int COIL_PIN = 26;  // ขาส่งสัญญาณ PWM ขับขดลวดผ่าน MOSFET

// ================= ตั้งค่า PWM (LEDC) =================
const int PWM_FREQ = 20000; // ความถี่ PWM 20kHz (เงียบ ไม่เกิดเสียงหวีดที่ขดลวด)
const int PWM_RES  = 8;     // ความละเอียด 8-bit (0 - 255)

WebServer server(80);

// ================= พารามิเตอร์ควบคุมระบบ =================
volatile int currentMode = 1;       // 1 = Perpetual Simulation (Closed-Loop), 2 = Tunable Harmonic (Open-Loop)
volatile float targetFreq = 1.00;   // ความถี่การผลัก (Hz) สำหรับโหมด 2
volatile int pulseWidthMs = 25;     // ระยะเวลาจ่ายไฟแต่ละพัลส์ (ms)
volatile int kickPower = 200;       // แรงผลัก PWM (0 - 255)
volatile int phaseDelayMs = 5;      // หน่วงเวลาหลังเจอเซนเซอร์ก่อนผลัก (ms)

// ตัวแปรจัดการสถานะเวลา
volatile bool sensorTriggered = false;
unsigned long lastTriggerTime = 0;
unsigned long pulseStartTime = 0;
unsigned long lastOscTime = 0;
bool isPulsing = false;
bool waitingDelay = false;
unsigned long delayStartTime = 0;
float measuredFreq = 0.0;

// Interrupt จับจังหวะลูกตุ้มผ่านเซนเซอร์
void IRAM_ATTR onHallTrigger() {
  unsigned long now = millis();
  if (now - lastTriggerTime > 150) { // Debounce ป้องกันสัญญาณรบกวน
    if (lastTriggerTime > 0) {
      measuredFreq = 1000.0 / (now - lastTriggerTime);
    }
    lastTriggerTime = now;
    sensorTriggered = true;
  }
}

// หน้าเว็บควบคุม
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="th">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Tunable Harmonic Pendulum Drive</title>
<style>
  body { font-family: sans-serif; background: #121212; color: #eee; margin: 0; padding: 20px; text-align: center; }
  .card { background: #1e1e1e; border-radius: 12px; padding: 20px; max-width: 450px; margin: auto; box-shadow: 0 4px 15px rgba(0,0,0,0.5); }
  h2 { color: #00e5ff; margin-bottom: 5px; font-size: 1.2rem; }
  p.sub { color: #888; font-size: 0.85rem; margin-top: 0; }
  .btn-group { display: flex; gap: 10px; margin: 15px 0; }
  button { flex: 1; padding: 12px; border: none; border-radius: 8px; font-weight: bold; cursor: pointer; background: #333; color: #fff; }
  button.active { background: #00e5ff; color: #000; }
  .control { text-align: left; margin: 15px 0; }
  label { display: flex; justify-content: space-between; font-size: 0.9rem; margin-bottom: 5px; }
  input[type=range] { width: 100%; accent-color: #00e5ff; }
  .status { background: #252525; padding: 10px; border-radius: 8px; margin-top: 15px; font-size: 0.9rem; color: #00ff88; }
</style>
</head>
<body>
<div class="card">
  <h2>Tunable Harmonic Pendulum Drive</h2>
  <p class="sub">โมดูลรักษาจังหวะเพนดูลัมไร้หยุด & ปรับความถี่</p>

  <div class="btn-group">
    <button id="m1" class="active" onclick="setMode(1)">1. Perpetual (Auto)</button>
    <button id="m2" onclick="setMode(2)">2. Harmonic (Freq)</button>
  </div>

  <div class="control" id="freqBox" style="opacity:0.4;">
    <label>ความถี่ขับเคลื่อน (Frequency): <span id="vFreq">1.00 Hz</span></label>
    <input type="range" id="freq" min="0.20" max="5.00" step="0.05" value="1.00" oninput="update()">
  </div>

  <div class="control">
    <label>แรงผลัก (Kick Power PWM): <span id="vPower">200</span></label>
    <input type="range" id="power" min="30" max="255" step="5" value="200" oninput="update()">
  </div>

  <div class="control">
    <label>ความกว้างพัลส์ (Pulse Width): <span id="vWidth">25 ms</span></label>
    <input type="range" id="width" min="5" max="100" step="1" value="25" oninput="update()">
  </div>

  <div class="control" id="delayBox">
    <label>หน่วงจังหวะเฟส (Phase Delay): <span id="vDelay">5 ms</span></label>
    <input type="range" id="delay" min="0" max="100" step="1" value="5" oninput="update()">
  </div>

  <div class="status" id="stat">กำลังเชื่อมต่อ...</div>
</div>

<script>
let mode = 1;
function setMode(m) {
  mode = m;
  document.getElementById('m1').className = (m === 1) ? 'active' : '';
  document.getElementById('m2').className = (m === 2) ? 'active' : '';
  document.getElementById('freqBox').style.opacity = (m === 2) ? '1' : '0.4';
  document.getElementById('delayBox').style.opacity = (m === 1) ? '1' : '0.4';
  update();
}
function update() {
  let f = document.getElementById('freq').value;
  let p = document.getElementById('power').value;
  let w = document.getElementById('width').value;
  let d = document.getElementById('delay').value;
  document.getElementById('vFreq').innerText = parseFloat(f).toFixed(2) + ' Hz';
  document.getElementById('vPower').innerText = p;
  document.getElementById('vWidth').innerText = w + ' ms';
  document.getElementById('vDelay').innerText = d + ' ms';
  fetch(`/set?m=${mode}&f=${f}&p=${p}&w=${w}&d=${d}`);
}
setInterval(() => {
  fetch('/status').then(r => r.text()).then(t => document.getElementById('stat').innerText = t);
}, 500);
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", index_html);
}

void handleSet() {
  if (server.hasArg("m")) currentMode = server.arg("m").toInt();
  if (server.hasArg("f")) targetFreq = server.arg("f").toFloat();
  if (server.hasArg("p")) kickPower = server.arg("p").toInt();
  if (server.hasArg("w")) pulseWidthMs = server.arg("w").toInt();
  if (server.hasArg("d")) phaseDelayMs = server.arg("d").toInt();
  server.send(200, "text/plain", "OK");
}

void handleStatus() {
  String s = "ความถี่ลูกตุ้มที่วัดได้: " + String(measuredFreq, 2) + " Hz";
  server.send(200, "text/plain", s);
}

void startPulse() {
  ledcWrite(COIL_PIN, kickPower);
  isPulsing = true;
  pulseStartTime = millis();
}

void setup() {
  Serial.begin(115200);
  pinMode(HALL_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(HALL_PIN), onHallTrigger, FALLING);

  // ตั้งค่า PWM สำหรับ ESP32 Arduino Core 3.x (หากใช้เวอร์ชันเก่า 2.x ให้เปลี่ยนเป็น ledcSetup + ledcAttachPin)
  ledcAttach(COIL_PIN, PWM_FREQ, PWM_RES);
  ledcWrite(COIL_PIN, 0);

  WiFi.softAP(ssid, password);
  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP()); // ค่าเริ่มต้นคือ 192.168.4.1

  server.on("/", handleRoot);
  server.on("/set", handleSet);
  server.on("/status", handleStatus);
  server.begin();
}

void loop() {
  server.handleClient();
  unsigned long now = millis();

  // โหมด 1: Perpetual-Motion Simulation (ป้อนกลับอัตโนมัติตามเซนเซอร์)
  if (currentMode == 1) {
    if (sensorTriggered) {
      sensorTriggered = false;
      waitingDelay = true;
      delayStartTime = now;
    }
    if (waitingDelay && (now - delayStartTime >= phaseDelayMs)) {
      waitingDelay = false;
      startPulse();
    }
  } 
  // โหมด 2: Tunable Harmonic Drive (สร้างความถี่อิสระเพื่อทดลองเรโซแนนซ์)
  else if (currentMode == 2) {
    sensorTriggered = false;
    unsigned long periodMs = (unsigned long)(1000.0 / targetFreq);
    if (now - lastOscTime >= periodMs) {
      lastOscTime = now;
      startPulse();
    }
  }

  // ตัดไฟขดลวดเมื่อครบเวลา Pulse Width
  if (isPulsing && (now - pulseStartTime >= pulseWidthMs)) {
    ledcWrite(COIL_PIN, 0);
    isPulsing = false;
  }
}
