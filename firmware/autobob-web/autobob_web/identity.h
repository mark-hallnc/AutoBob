#pragma once

#include <Arduino.h>

void identityBegin();
const uint8_t* identityMac();
const char* identityId();
const char* identityName();
const char* identitySsid();
const char* identityHostname();
bool identitySetName(const char* name);
void identityFormatDefaultName(char* out, size_t outSize);
