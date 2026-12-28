#include "motor.h"

#include "config.h"
#include "pins.h"

static MotorState g_state = MOTOR_STOP;

static void writePin(int pin, bool high) {
  if (!pinEnabled(pin)) return;
  digitalWrite(pin, high ? HIGH : LOW);
}

static void writeLed(bool on) {
  if (!pinEnabled(STATUS_LED_PIN)) return;
  bool level = STATUS_LED_ACTIVE_HIGH ? on : !on;
  digitalWrite(STATUS_LED_PIN, level ? HIGH : LOW);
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
  if (pinEnabled(STATUS_LED_PIN)) {
    pinMode(STATUS_LED_PIN, OUTPUT);
  }
  motorStop();
}

void motorStop() {
  writePin(MOTOR_IN1_PIN, false);
  writePin(MOTOR_IN2_PIN, false);
  writeLed(false);
  g_state = MOTOR_STOP;
}

void motorUp() {
  writePin(MOTOR_IN1_PIN, true);
  writePin(MOTOR_IN2_PIN, false);
  writeLed(true);
  g_state = MOTOR_UP;
}

void motorDown() {
  writePin(MOTOR_IN1_PIN, false);
  writePin(MOTOR_IN2_PIN, true);
  writeLed(true);
  g_state = MOTOR_DOWN;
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

void motorSetLed(bool on) {
  writeLed(on);
}
