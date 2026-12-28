#pragma once

#include <Arduino.h>

void fleetBegin();
void fleetLoop();
bool fleetReady();
uint8_t fleetOnlineCount();
bool fleetIsSelfId(const char* id);
bool fleetRelayCommand(const char* targetId, const char* cmd, const char* extra);
void fleetBroadcastAllStop();
void fleetFormatJson(char* out, size_t outSize);
void fleetFormatStatus(char* out, size_t outSize);
