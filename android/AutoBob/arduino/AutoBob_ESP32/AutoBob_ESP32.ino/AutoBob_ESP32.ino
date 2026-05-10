#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

// -------------------- Pin setup --------------------
#define MOTOR_IN1 26
#define MOTOR_IN2 27

#define GREEN_LED 18
#define RED_LED   19

// -------------------- Safety settings --------------------
// If the ESP32 does not receive a command for this long,
// it automatically stops the motor.
const unsigned long COMMAND_TIMEOUT_MS = 500;

unsigned long lastCommandTime = 0;
String currentCommand = "STOP";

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
  else if (command == "CALIBRATE" || command == "ZERO" || command == "RESET_DEPTH") {
    SerialBT.println("CALIBRATE: ZERO");
  }
  else {
    SerialBT.print("UNKNOWN COMMAND: ");
    SerialBT.println(command);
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
