#pragma once

#include <Arduino.h>

void depthBegin();
void depthUpdate();
void depthCalibrate();
float depthFeet();
bool depthEncoderPresent();
const char* depthSourceName();
