#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// ===== WiFi SoftAP =====
const char* ssid = "NodeMCU_Car";
const char* password = "12345678";

// ===== Motor Pins =====
#define ENA D0
#define IN1 D1
#define IN2 D2
#define IN3 D3
#define IN4 D4
#define ENB D5

// ===== Servo Pins =====
#define SERVO1_PIN D6
#define SERVO2_PIN D7

ESP8266WebServer server(80);
Servo servo1;
Servo servo2;

// ===== Motor Soft Start Settings =====
int rampDelay = 10;      // ms between analogWrite steps
int maxSpeed = 200;      // max analogWrite value (0–255)

// ===== Movement Functions =====
void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void rampMotor(int targetA, int targetB) {
  for (int i = 0; i <= targetA || i <= targetB; i += 5) {
    if (i <= targetA) analogWrite(ENA, i);
    if (i <= targetB) analogWrite(ENB, i);
    delay(rampDelay);
  }
}

void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  rampMotor(maxSpeed, maxSpeed);
}

void moveBackward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  rampMotor(maxSpeed, maxSpeed);
}

void turnLeft() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  rampMotor(maxSpeed * 0.7, maxSpeed * 0.7);
}

void turnRight() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  rampMotor(maxSpeed * 0.7, maxSpeed * 0.7);
}

// ===== HTML Web Page =====
String htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
<title>NodeMCU Car</title>
<style>
body {
  font-family: 'Arial', sans-serif;
  text-align: center;
  background: linear-gradient(135deg, #1e293b, #0f172a);
  color: white;
  user-select: none;
  -webkit-user-select: none;
  -ms-user-select: none;
  touch-action: manipulation;
  margin: 0;
  padding: 20px;
  min-height: 100vh;
}

.container {
  max-width: 500px;
  margin: 0 auto;
}

h2 {
  margin-bottom: 30px;
  color: #60a5fa;
  text-shadow: 0 2px 4px rgba(0,0,0,0.3);
}

.controller {
  position: relative;
  width: 300px;
  height: 300px;
  margin: 0 auto 30px;
  background: #334155;
  border-radius: 50%;
  box-shadow: 0 10px 30px rgba(0,0,0,0.4), inset 0 4px 8px rgba(255,255,255,0.1);
  border: 8px solid #475569;
}

.d-pad {
  position: absolute;
  width: 180px;
  height: 180px;
  top: 50%;
  left: 50%;
  transform: translate(-50%, -50%);
}

.d-pad-btn {
  position: absolute;
  width: 60px;
  height: 60px;
  background: #4b5563;
  border: none;
  border-radius: 12px;
  color: white;
  font-size: 1.5em;
  font-weight: bold;
  box-shadow: 0 4px 8px rgba(0,0,0,0.3);
  transition: all 0.1s ease;
  touch-action: manipulation;
}

.d-pad-btn:active {
  transform: scale(0.95);
  box-shadow: 0 2px 4px rgba(0,0,0,0.2);
}

.up { top: 0; left: 50%; transform: translateX(-50%); background: #10b981; }
.down { bottom: 0; left: 50%; transform: translateX(-50%); background: #ef4444; }
.left { left: 0; top: 50%; transform: translateY(-50%); background: #f59e0b; }
.right { right: 0; top: 50%; transform: translateY(-50%); background: #3b82f6; }

.center-btn {
  position: absolute;
  top: 50%; left: 50%;
  transform: translate(-50%, -50%);
  width: 70px; height: 70px;
  border-radius: 50%;
  background: #dc2626;
  border: 4px solid #ef4444;
  color: white;
  font-weight: bold;
  box-shadow: 0 4px 12px rgba(0,0,0,0.3);
  touch-action: manipulation;
}

.center-btn:active {
  background: #b91c1c;
  transform: translate(-50%, -50%) scale(0.95);
}

.slider-container {
  background: linear-gradient(135deg, #334155, #475569);
  padding: 20px;
  border-radius: 20px;
  box-shadow: 0 8px 20px rgba(0,0,0,0.3);
  margin: 20px auto;
  max-width: 400px;
  border: 2px solid #4b5563;
}

.slider-container h3 { color: #93c5fd; margin-bottom: 10px; }

input[type=range] {
  width: 100%; height: 15px;
  border-radius: 10px;
  background: #1e293b;
  outline: none; -webkit-appearance: none;
}

input[type=range]::-webkit-slider-thumb {
  -webkit-appearance: none;
  width: 25px; height: 25px;
  border-radius: 50%;
  background: #60a5fa;
  cursor: pointer;
  box-shadow: 0 2px 6px rgba(0,0,0,0.3);
}

.status {
  margin-top: 20px;
  padding: 15px;
  background: #334155;
  border-radius: 15px;
  font-size: 0.9em;
  color: #cbd5e1;
}

.status strong { color: #60a5fa; }
</style>
</head>
<body>
<div class="container">
  <h2>NodeMCU Car Controller</h2>
  
  <div class="controller">
    <div class="d-pad">
      <button class="d-pad-btn up" ontouchstart="go('forward')" onmousedown="go('forward')" ontouchend="go('stop')" onmouseup="go('stop')">F</button>
      <button class="d-pad-btn down" ontouchstart="go('backward')" onmousedown="go('backward')" ontouchend="go('stop')" onmouseup="go('stop')">B</button>
      <button class="d-pad-btn left" ontouchstart="go('left')" onmousedown="go('left')" ontouchend="go('stop')" onmouseup="go('stop')">L</button>
      <button class="d-pad-btn right" ontouchstart="go('right')" onmousedown="go('right')" ontouchend="go('stop')" onmouseup="go('stop')">R</button>
      <button class="center-btn" ontouchstart="go('stop')" onmousedown="go('stop')">STOP</button>
    </div>
  </div>

  <div class="slider-container">
    <h3>Servo 1 Control</h3>
    <input type="range" min="0" max="180" value="90" id="servo1Slider" oninput="updateServo(1)">
    <p>Angle: <span id="servo1Angle">90</span>°</p>
  </div>

  <div class="slider-container">
    <h3>Servo 2 Control</h3>
    <input type="range" min="0" max="180" value="90" id="servo2Slider" oninput="updateServo(2)">
    <p>Angle: <span id="servo2Angle">90</span>°</p>
  </div>

  <div class="status">
    <strong>Controller Ready</strong><br>
    Use D-Pad to move | Sliders to control servos
  </div>
</div>

<script>
function go(cmd) {
  fetch('/' + cmd);
}

function updateServo(num) {
  const slider = document.getElementById('servo' + num + 'Slider');
  const angle = slider.value;
  document.getElementById('servo' + num + 'Angle').textContent = angle;
  fetch('/servo' + num + '?angle=' + angle);
}

document.addEventListener('contextmenu', e => e.preventDefault());
</script>
</body>
</html>
)rawliteral";

// ===== Setup =====
void setup() {
  Serial.begin(115200);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  servo1.attach(SERVO1_PIN);
  servo2.attach(SERVO2_PIN);
  servo1.write(90);
  servo2.write(90);

  stopMotors();

  WiFi.softAP(ssid, password);
  Serial.println("WiFi SoftAP started!");
  Serial.print("SSID: "); Serial.println(ssid);
  Serial.print("IP Address: "); Serial.println(WiFi.softAPIP());

  // Motor routes
  server.on("/", []() { server.send(200, "text/html", htmlPage); });
  server.on("/forward", []() { moveForward(); server.send(200, "text/plain", "forward"); });
  server.on("/backward", []() { moveBackward(); server.send(200, "text/plain", "backward"); });
  server.on("/left", []() { turnLeft(); server.send(200, "text/plain", "left"); });
  server.on("/right", []() { turnRight(); server.send(200, "text/plain", "right"); });
  server.on("/stop", []() { stopMotors(); server.send(200, "text/plain", "stop"); });

  // Servo routes
  server.on("/servo1", []() {
    if (server.hasArg("angle")) {
      int angle = server.arg("angle").toInt();
      servo1.write(angle);
      Serial.printf("Servo1 → %d°\n", angle);
    }
    server.send(200, "text/plain", "servo1 ok");
  });

  server.on("/servo2", []() {
    if (server.hasArg("angle")) {
      int angle = server.arg("angle").toInt();
      servo2.write(angle);
      Serial.printf("Servo2 → %d°\n", angle);
    }
    server.send(200, "text/plain", "servo2 ok");
  });

  server.begin();
  Serial.println("Server running...");
}

void loop() {
  server.handleClient();
}
