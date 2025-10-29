// Motor Pins
#define ENA 2
#define IN1 3
#define IN2 4
#define IN3 5
#define IN4 6
#define ENB 7

#define RELAY 8  // Relay control pin for pump

char command;
int speed = 130; // default speed (0-255)
bool pumpState = false;

void setup() {
  Serial.begin(9600); // Bluetooth default baud
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(RELAY, OUTPUT);
  digitalWrite(RELAY, LOW); // Pump OFF initially
}

void loop() {
  if (Serial.available()) {
    command = Serial.read();

    switch (command) {
      case 'F': // Forward
        digitalWrite(IN1, HIGH);
        digitalWrite(IN2, LOW);
        digitalWrite(IN3, LOW);
        digitalWrite(IN4, HIGH);
        analogWrite(ENA, speed);
        analogWrite(ENB, speed);
        break;

      case 'B': // Backward
        digitalWrite(IN1, LOW);
        digitalWrite(IN2, HIGH);
        digitalWrite(IN3, HIGH);
        digitalWrite(IN4, LOW);
        analogWrite(ENA, speed);
        analogWrite(ENB, speed);
        break;

      case 'L': // Left turn
        digitalWrite(IN1, HIGH);
        digitalWrite(IN2, LOW);
        digitalWrite(IN3, HIGH);
        digitalWrite(IN4, LOW);
        analogWrite(ENA, speed);
        analogWrite(ENB, speed);
        break;

      case 'R': // Right turn
        digitalWrite(IN1, LOW);
        digitalWrite(IN2, HIGH);
        digitalWrite(IN3, LOW);
        digitalWrite(IN4, HIGH);
        analogWrite(ENA, speed);
        analogWrite(ENB, speed);
        break;

      case 'S': // Stop
        digitalWrite(IN1, LOW);
        digitalWrite(IN2, LOW);
        digitalWrite(IN3, LOW);
        digitalWrite(IN4, LOW);
        break;

      case '+': // Increase speed
        speed += 25;
        if (speed > 255) speed = 255;
        break;

      case '-': // Decrease speed
        speed -= 25;
        if (speed < 0) speed = 0;
        break;

      case 'k': // Turn pump ON
        digitalWrite(RELAY, HIGH);
        pumpState = true;
        break;

      case 'K': // Turn pump OFF
        digitalWrite(RELAY, LOW);
        pumpState = false;
        break;
    }
  }
}
