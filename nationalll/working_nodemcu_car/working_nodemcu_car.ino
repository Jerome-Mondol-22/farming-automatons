#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <SoftwareSerial.h>

// ====== WiFi Access Point ======
const char* ssid = "RobotController";
const char* password = "control123";

// ====== Communication with ESP32 ======
SoftwareSerial espSerial(D7, D6); // RX, TX - Connect to ESP32's Serial2

// ====== Motor Pins ======
#define ENA D5
#define IN1 D4
#define IN2 D3
#define IN3 D2
#define IN4 D1
#define ENB D0

ESP8266WebServer server(80);

// ====== Movement Functions ======
void stopCar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void moveForward() {
  analogWrite(ENA, 250);
  analogWrite(ENB, 250);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void moveBackward() {
  analogWrite(ENA, 250);
  analogWrite(ENB, 250);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnLeft() {
  analogWrite(ENA, 200);
  analogWrite(ENB, 200);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void turnRight() {
  analogWrite(ENA, 200);
  analogWrite(ENB, 200);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

// ====== HTML Dashboard ======
String dashboardHTML() {
  return R"rawliteral(
  <!DOCTYPE html>
  <html>
  <head>
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Robot Controller</title>
    <style>
      body {
        background: #0d1117;
        color: #fff;
        font-family: Arial, sans-serif;
        text-align: center;
        margin: 0;
        padding: 20px;
      }
      h2 {
        color: #00ffcc;
        margin-top: 10px;
      }
      .controls {
        display: flex;
        flex-direction: column;
        align-items: center;
        margin-top: 20px;
      }
      .row {
        display: flex;
        justify-content: center;
      }
      button {
        width: 100px;
        height: 100px;
        margin: 10px;
        font-size: 24px;
        background: #222;
        border: none;
        border-radius: 20px;
        color: white;
        transition: 0.2s;
        cursor: pointer;
      }
      button:active {
        background: #00ffcc;
        color: #000;
        transform: scale(0.95);
      }
      .servo-section {
        margin-top: 40px;
        background: #111;
        padding: 20px;
        border-radius: 15px;
        box-shadow: 0 0 15px #00ffcc33;
      }
      .slider-container {
        margin: 20px auto;
        width: 90%;
        max-width: 400px;
        background: #222;
        padding: 15px;
        border-radius: 10px;
      }
      input[type="range"] {
        width: 100%;
        margin-top: 10px;
      }
      label {
        font-size: 18px;
        color: #00ffcc;
      }
      span {
        color: #fff;
        font-size: 16px;
      }
      .status {
        margin-top: 20px;
        padding: 10px;
        background: #222;
        border-radius: 10px;
      }
    </style>
  </head>
  <body>
    <h2>Robot Controller</h2>
    <div class="status">
      <p>NodeMCU: Motor Control + Web Server</p>
      <p>ESP32: Sensors + Servo Control</p>
    </div>

    <!-- ===== Car Controls ===== -->
    <div class="controls">
      <h2>Motor Control</h2>
      <div class="row">
        <button onmousedown="send('forward')" ontouchstart="send('forward')" 
                onmouseup="send('stop')" ontouchend="send('stop')">F</button>
      </div>
      <div class="row">
        <button onmousedown="send('left')" ontouchstart="send('left')" 
                onmouseup="send('stop')" ontouchend="send('stop')">L</button>
        <button onmousedown="send('stop')" ontouchstart="send('stop')">STOP</button>
        <button onmousedown="send('right')" ontouchstart="send('right')" 
                onmouseup="send('stop')" ontouchend="send('stop')">R</button>
      </div>
      <div class="row">
        <button onmousedown="send('backward')" ontouchstart="send('backward')" 
                onmouseup="send('stop')" ontouchend="send('stop')">B</button>
      </div>
    </div>

    <!-- ===== Servo Controls ===== -->
    <div class="servo-section">
      <h2>Servo Control (on ESP32)</h2>
      <div class="slider-container">
        <label>Servo 1: <span id="val1">90</span>°</label>
        <input type="range" min="0" max="180" value="90" id="servo1" oninput="updateServo(1, this.value)">
      </div>

      <div class="slider-container">
        <label>Servo 2: <span id="val2">90</span>°</label>
        <input type="range" min="0" max="180" value="90" id="servo2" oninput="updateServo(2, this.value)">
      </div>

      <div class="slider-container">
        <label>Servo 3: <span id="val3">90</span>°</label>
        <input type="range" min="0" max="180" value="90" id="servo3" oninput="updateServo(3, this.value)">
      </div>
    </div>

    <script>
      function send(cmd) {
        fetch('/' + cmd);
        console.log('Motor command: ' + cmd);
      }
      
      function updateServo(num, val) {
        document.getElementById("val" + num).innerText = val;
        // Get all servo values and send together
        let servo1 = document.getElementById("servo1").value;
        let servo2 = document.getElementById("servo2").value;
        let servo3 = document.getElementById("servo3").value;
        
        fetch(`/servos?s1=${servo1}&s2=${servo2}&s3=${servo3}`);
        console.log('Servos: ' + servo1 + ',' + servo2 + ',' + servo3);
      }
    </script>
  </body>
  </html>
  )rawliteral";
}

void setup() {
  Serial.begin(115200);
  espSerial.begin(9600); // Communication with ESP32
  
  // Motor setup
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  stopCar();

  // WiFi setup
  WiFi.softAP(ssid, password);
  Serial.println();
  Serial.print("WiFi AP started: ");
  Serial.println(ssid);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  // ====== Routes ======
  server.on("/", []() { 
    server.send(200, "text/html", dashboardHTML()); 
  });

  // Motor routes
  server.on("/forward", []() { 
    moveForward(); 
    server.send(200, "text/plain", "forward"); 
  });
  server.on("/backward", []() { 
    moveBackward(); 
    server.send(200, "text/plain", "backward"); 
  });
  server.on("/left", []() { 
    turnLeft(); 
    server.send(200, "text/plain", "left"); 
  });
  server.on("/right", []() { 
    turnRight(); 
    server.send(200, "text/plain", "right"); 
  });
  server.on("/stop", []() { 
    stopCar(); 
    server.send(200, "text/plain", "stop"); 
  });

  // Servo control route - sends commands to ESP32
  server.on("/servos", []() {
    int s1 = server.arg("s1").toInt();
    int s2 = server.arg("s2").toInt();
    int s3 = server.arg("s3").toInt();
    
    // Send servo angles to ESP32 in format: "90,120,45\n"
    String servoCommand = String(s1) + "," + String(s2) + "," + String(s3) + "\n";
    espSerial.print(servoCommand);
    
    Serial.println("Sent to ESP32: " + servoCommand);
    server.send(200, "text/plain", "servos updated");
  });

  server.begin();
  Serial.println("NodeMCU Server started!");
  Serial.println("Ready to control motors and servos!");
}

void loop() {
  server.handleClient();
}