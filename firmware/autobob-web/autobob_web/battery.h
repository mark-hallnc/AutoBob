#pragma once

#include <Arduino.h>

void batteryBegin();
void batteryUpdate();
bool batteryPresent();
float batteryVolts();
