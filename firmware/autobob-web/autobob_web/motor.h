#pragma once

#include <Arduino.h>

enum MotorState : uint8_t {
  MOTOR_STOP = 0,
  MOTOR_UP = 1,
  MOTOR_DOWN = 2
};

void motorBegin();
void motorUp();
void motorDown();
void motorStop();
MotorState motorState();
const char* motorStateName();
bool motorIsRunning();
void motorSetLed(bool on);
