#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

// -------------------- Pin setup --------------------
#define MOTOR_IN1 18
#define MOTOR_IN2 19

#define GREEN_LED 34
//Changing this affects motor power
#define RED_LED   35
//Changing this affects motor power

// -------------------- Physical button pins --------------------
#define BUTTON_UP        13
#define BUTTON_DOWN      14
#define BUTTON_CALIBRATE 25

// -------------------- Safety settings --------------------
// If the ESP32 does not receive a command for this long,
// it automatically stops the motor.
const unsigned long COMMAND_TIMEOUT_MS = 500;

unsigned long lastCommandTime = 0;
String currentCommand = "STOP";

// Track physical button state
bool physicalButtonActive = false;
bool lastCalibrateButtonState = HIGH;

// -------------------- Motor functions --------------------

void stopMotor() {
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  currentCommand = "STOP";
}

void motorUp() {
  digitalWrite(MOTOR_IN1, HIGH);
  digitalWrite(MOTOR_IN2, LOW);

  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(RED_LED, LOW);

  currentCommand = "UP";
}

void motorDown() {
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, HIGH);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, HIGH);

  currentCommand = "DOWN";
}

void handleCommand(String command) {
  command.trim();
  command.toUpperCase();

  lastCommandTime = millis();

  Serial.print("Received command: ");
  Serial.println(command);

  if (command == "UP") {
    motorUp();
    SerialBT.println("OK: UP");
  }
  else if (command == "DOWN") {
    motorDown();
    SerialBT.println("OK: DOWN");
  }
  else if (command == "STOP") {
    stopMotor();
    SerialBT.println("OK: STOP");
  }
  else if (command == "STATUS") {
    SerialBT.print("STATUS: ");
    SerialBT.println(currentCommand);
  }
  else {
    SerialBT.print("UNKNOWN COMMAND: ");
    SerialBT.println(command);
  }
}

// -------------------- Physical button handling --------------------

void handlePhysicalButtons() {
  bool upPressed = digitalRead(BUTTON_UP) == LOW;
  bool downPressed = digitalRead(BUTTON_DOWN) == LOW;
  bool calibratePressed = digitalRead(BUTTON_CALIBRATE) == LOW;

  // Calibrate/reset button - triggers once per press
  if (calibratePressed && lastCalibrateButtonState == HIGH) {
    Serial.println("CALIBRATE: ZERO");
    SerialBT.println("CALIBRATE: ZERO");
  }

  lastCalibrateButtonState = calibratePressed ? LOW : HIGH;

  // UP/DOWN hold buttons
  if (upPressed && !downPressed) {
    motorUp();
    lastCommandTime = millis();
    physicalButtonActive = true;
  }
  else if (downPressed && !upPressed) {
    motorDown();
    lastCommandTime = millis();
    physicalButtonActive = true;
  }
  else {
    if (physicalButtonActive) {
      stopMotor();
      Serial.println("Physical button released: STOP");
      SerialBT.println("Physical button released: STOP");
      physicalButtonActive = false;
    }
  }
}

// -------------------- Setup --------------------

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  pinMode(BUTTON_UP, INPUT_PULLUP);
  pinMode(BUTTON_DOWN, INPUT_PULLUP);
  pinMode(BUTTON_CALIBRATE, INPUT_PULLUP);

  stopMotor();

  SerialBT.begin("AutoBob-ESP32");

  Serial.println("AutoBob ESP32 started");
  Serial.println("Pair Bluetooth device with: AutoBob-ESP32");
  Serial.println("Commands: UP, DOWN, STOP, STATUS");

  SerialBT.println("AutoBob ESP32 ready");
  SerialBT.println("Commands: UP, DOWN, STOP, STATUS");
}

// -------------------- Main loop --------------------

void loop() {
  handlePhysicalButtons();

  // Read commands from phone Bluetooth terminal/app
  if (SerialBT.available()) {
    String command = SerialBT.readStringUntil('\n');
    handleCommand(command);
  }

  // Optional: allow commands from Arduino Serial Monitor too
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    handleCommand(command);
  }

  // Safety timeout: stop if app stops sending commands
  if (currentCommand != "STOP") {
    if (millis() - lastCommandTime > COMMAND_TIMEOUT_MS) {
      Serial.println("Safety timeout: stopping motor");
      SerialBT.println("Safety timeout: STOP");
      stopMotor();
    }
  }
}