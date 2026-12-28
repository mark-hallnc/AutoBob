#pragma once

#include <Arduino.h>

enum CommandSource : uint8_t {
  CMD_SRC_SERIAL = 0,
  CMD_SRC_WS = 1,
  CMD_SRC_ESPNOW = 2
};

typedef void (*ReplyFn)(const char* line);

void commandsBegin();
void commandsHandle(const char* raw, CommandSource source, ReplyFn reply);
void commandsApplyLocal(const char* raw, CommandSource source, ReplyFn reply);
void commandsOnWsDisconnect();
void commandsWatchdog();
void commandsFormatStatus(char* out, size_t outSize);
void commandsFormatTelemetry(char* out, size_t outSize);
