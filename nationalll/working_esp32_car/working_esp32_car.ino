#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <MPU6050.h>
#include <DHT.h>

// ====== Servo Setup ======
Servo servo1, servo2, servo3;
int pin1 = 25, pin2 = 26, pin3 = 27;

// ====== LCD Setup ======
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ====== MPU6050 Setup ======
MPU6050 mpu(0x68);

// ====== DHT11 Setup ======
#define DHT_PIN 17
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// ====== Ultrasonic Setup ======
#define TRIG_PIN 18
#define ECHO_PIN 19

// ====== Rain Sensor Setup ======
#define RAIN_PIN 4

// ====== Display States ======
enum DisplayState { SHOW_ENVIRONMENT, SHOW_MPU_DATA };

// ====== Sensor Variables ======
float temperature = 0, humidity = 0;
long duration = 0, distance = 0;
int rainValue = 0;
int16_t ax = 0, ay = 0, az = 0, gx = 0, gy = 0, gz = 0;
bool mpuConnected = false;

// ====== Timing and state variables ======
unsigned long lastSensorRead = 0;
unsigned long lastDisplayChange = 0;
unsigned long lastMPURead = 0;
unsigned long lastSerialPrint = 0;
DisplayState currentDisplay = SHOW_ENVIRONMENT;

const unsigned long SENSOR_READ_INTERVAL = 2000;
const unsigned long DISPLAY_CHANGE_INTERVAL = 4000;
const unsigned long MPU_READ_INTERVAL = 150;
const unsigned long SERIAL_PRINT_INTERVAL = 3000;

String incomingMsg = "";

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 15); // Communication with NodeMCU

  // Initialize Servos
  servo1.attach(pin1);
  servo2.attach(pin2);
  servo3.attach(pin3);

  // Initialize I2C
  Wire.begin(21, 22);
  Wire.setClock(100000);
  delay(100);

  // Initialize LCD
  initializeLCD();

  // Initialize DHT11
  dht.begin();

  // Initialize Ultrasonic
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  // Initialize Rain Sensor
  pinMode(RAIN_PIN, INPUT);

  // Initialize MPU6050
  initializeMPU6050();

  Serial.println("✅ ESP32 Ready: Sensors + Servos Active");
}

void initializeLCD() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("ESP32 Sensor Hub");
  delay(1000);
}

void initializeMPU6050() {
  Serial.println("Initializing MPU6050...");
  for (int i = 0; i < 5; i++) {
    mpu.initialize();
    delay(100);
    if (mpu.testConnection()) {
      mpuConnected = true;
      Serial.println("MPU6050 connected!");
      mpu.setFullScaleGyroRange(MPU6050_GYRO_FS_250);
      mpu.setFullScaleAccelRange(MPU6050_ACCEL_FS_2);
      mpu.setDLPFMode(MPU6050_DLPF_BW_10);
      return;
    }
    Serial.print("Retry "); Serial.println(i + 1);
    delay(500);
  }
  Serial.println("⚠️ MPU6050 not found.");
}

void loop() {
  handleServoCommands();
  unsigned long currentMillis = millis();

  if (currentMillis - lastSensorRead >= SENSOR_READ_INTERVAL) {
    readAllSensors();
    lastSensorRead = currentMillis;
  }

  if (mpuConnected && (currentMillis - lastMPURead >= MPU_READ_INTERVAL)) {
    readMPU6050();
    lastMPURead = currentMillis;
  }

  updateDisplay();

  if (currentMillis - lastSerialPrint >= SERIAL_PRINT_INTERVAL) {
    printSerialData();
    lastSerialPrint = currentMillis;
  }

  delay(1); // small relief for PWM timing
}

void handleServoCommands() {
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n') {
      incomingMsg.trim();
      int comma1 = incomingMsg.indexOf(',');
      int comma2 = incomingMsg.indexOf(',', comma1 + 1);

      if (comma1 > 0 && comma2 > comma1) {
        int angle1 = incomingMsg.substring(0, comma1).toInt();
        int angle2 = incomingMsg.substring(comma1 + 1, comma2).toInt();
        int angle3 = incomingMsg.substring(comma2 + 1).toInt();

        servo1.write(constrain(angle1, 0, 180));
        servo2.write(constrain(angle2, 0, 180));
        servo3.write(constrain(angle3, 0, 180));

        Serial.println("Servo angles: " + String(angle1) + "," + String(angle2) + "," + String(angle3));
      }
      incomingMsg = "";
    } else incomingMsg += c;
  }
}

void readAllSensors() {
  readDHT11();
  readUltrasonic();
  readRainSensor();
}

void readDHT11() {
  float newTemp = dht.readTemperature();
  float newHumidity = dht.readHumidity();

  if (!isnan(newTemp)) temperature = newTemp;
  if (!isnan(newHumidity)) humidity = newHumidity;
}

void readUltrasonic() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  duration = pulseIn(ECHO_PIN, HIGH, 30000);
  distance = (duration == 0) ? 0 : (duration * 0.034 / 2);
  if (distance < 2 || distance > 400) distance = 0;
}

void readRainSensor() {
  rainValue = analogRead(RAIN_PIN);
}

void readMPU6050() {
  mpu.getAcceleration(&ax, &ay, &az);
  mpu.getRotation(&gx, &gy, &gz);
}

void updateDisplay() {
  unsigned long currentMillis = millis();
  if (currentMillis - lastDisplayChange >= DISPLAY_CHANGE_INTERVAL) {
    currentDisplay = (currentDisplay == SHOW_ENVIRONMENT) ? SHOW_MPU_DATA : SHOW_ENVIRONMENT;
    lastDisplayChange = currentMillis;
    lcd.clear();
  }

  if (currentDisplay == SHOW_ENVIRONMENT) displayEnvironmentData();
  else if (mpuConnected) displayMPUData();
}

void displayEnvironmentData() {
  lcd.setCursor(0, 0);
  lcd.print("T:"); lcd.print(temperature, 1);
  lcd.print("C H:"); lcd.print(humidity, 0); lcd.print("%  ");

  lcd.setCursor(0, 1);
  lcd.print("D:"); lcd.print(distance); lcd.print("cm R:"); lcd.print(rainValue);
}

void displayMPUData() {
  lcd.setCursor(0, 0);
  lcd.print("A:"); lcd.print(ax / 16384.0, 1); lcd.print(","); lcd.print(ay / 16384.0, 1);

  lcd.setCursor(0, 1);
  lcd.print("G:"); lcd.print(gx / 131.0, 0); lcd.print(","); lcd.print(gy / 131.0, 0);
}

void printSerialData() {
  Serial.println("\n=== ESP32 Sensor Data ===");
  Serial.printf("Temperature: %.2f °C\n", temperature);
  Serial.printf("Humidity: %.2f %%\n", humidity);
  Serial.printf("Distance: %ld cm\n", distance);
  Serial.printf("Rain Value: %d\n", rainValue);
  if (mpuConnected) {
    Serial.printf("Accelerometer - X: %.2f Y: %.2f Z: %.2f\n",
                  ax / 16384.0, ay / 16384.0, az / 16384.0);
  } else {
    Serial.println("MPU6050: Not connected");
  }
}
