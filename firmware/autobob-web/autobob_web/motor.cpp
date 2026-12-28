#include "motor.h"

#include "config.h"
#include "pins.h"

static MotorState g_state = MOTOR_STOP;

static void writePin(int pin, bool high) {
  if (!pinEnabled(pin)) return;
  digitalWrite(pin, high ? HIGH : LOW);
}

static void writeActiveLowLed(int pin, bool on) {
  if (!pinEnabled(pin)) return;
  digitalWrite(pin, on ? LOW : HIGH);
}

static void writeStatusLed(bool on) {
  if (!pinEnabled(STATUS_LED_PIN)) return;
  bool level = STATUS_LED_ACTIVE_HIGH ? on : !on;
  digitalWrite(STATUS_LED_PIN, level ? HIGH : LOW);
}

static void writeRgb(bool red, bool green, bool blue) {
  writeActiveLowLed(LED_R_PIN, red);
  writeActiveLowLed(LED_G_PIN, green);
  writeActiveLowLed(LED_B_PIN, blue);
}

static void showMotorLeds() {
  if (motorFault()) {
    writeRgb(true, false, false);
    writeStatusLed(true);
    return;
  }
  if (g_state == MOTOR_UP) {
    writeRgb(false, true, false);
    writeStatusLed(true);
  } else if (g_state == MOTOR_DOWN) {
    writeRgb(false, false, true);
    writeStatusLed(true);
  } else {
    writeRgb(false, false, false);
    writeStatusLed(false);
  }
}

void motorBegin() {
  if (pinEnabled(MOTOR_IN1_PIN)) {
    pinMode(MOTOR_IN1_PIN, OUTPUT);
  }
  if (pinEnabled(MOTOR_IN2_PIN)) {
    pinMode(MOTOR_IN2_PIN, OUTPUT);
  }
  if (pinEnabled(MOTOR_NSLEEP_PIN)) {
    pinMode(MOTOR_NSLEEP_PIN, OUTPUT);
    digitalWrite(MOTOR_NSLEEP_PIN, HIGH);  // wake DRV8833
  }
  if (pinEnabled(MOTOR_NFAULT_PIN)) {
    pinMode(MOTOR_NFAULT_PIN, INPUT_PULLUP);
  }
  if (pinEnabled(LED_R_PIN)) pinMode(LED_R_PIN, OUTPUT);
  if (pinEnabled(LED_G_PIN)) pinMode(LED_G_PIN, OUTPUT);
  if (pinEnabled(LED_B_PIN)) pinMode(LED_B_PIN, OUTPUT);
  if (pinEnabled(STATUS_LED_PIN)) {
    pinMode(STATUS_LED_PIN, OUTPUT);
  }
  writeRgb(false, false, false);
  motorStop();
}

void motorStop() {
  writePin(MOTOR_IN1_PIN, false);
  writePin(MOTOR_IN2_PIN, false);
  g_state = MOTOR_STOP;
  showMotorLeds();
}

void motorUp() {
  if (motorFault()) {
    motorStop();
    return;
  }
  writePin(MOTOR_IN1_PIN, true);
  writePin(MOTOR_IN2_PIN, false);
  g_state = MOTOR_UP;
  showMotorLeds();
}

void motorDown() {
  if (motorFault()) {
    motorStop();
    return;
  }
  writePin(MOTOR_IN1_PIN, false);
  writePin(MOTOR_IN2_PIN, true);
  g_state = MOTOR_DOWN;
  showMotorLeds();
}

MotorState motorState() {
  return g_state;
}

const char* motorStateName() {
  switch (g_state) {
    case MOTOR_UP:
      return "UP";
    case MOTOR_DOWN:
      return "DOWN";
    default:
      return "STOP";
  }
}

bool motorIsRunning() {
  return g_state != MOTOR_STOP;
}

bool motorFault() {
  if (!pinEnabled(MOTOR_NFAULT_PIN)) return false;
  return digitalRead(MOTOR_NFAULT_PIN) == LOW;
}

void motorPollFault() {
  if (motorFault() && motorIsRunning()) {
    Serial.println("DRV8833 nFAULT: stopping motor");
    motorStop();
  } else if (motorFault()) {
    showMotorLeds();
  }
}

void motorSetLed(bool on) {
  if (motorFault()) {
    writeRgb(true, false, false);
    writeStatusLed(true);
    return;
  }
  if (motorIsRunning()) {
    showMotorLeds();
    return;
  }
  // Idle heartbeat: blue on the V16 RGB LED, or the DevKit status LED.
  writeRgb(false, false, on);
  writeStatusLed(on);
}
