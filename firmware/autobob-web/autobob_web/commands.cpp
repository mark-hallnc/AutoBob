#include "commands.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "battery.h"
#include "config.h"
#include "depth.h"
#include "motor.h"
#include "ws_server.h"

static unsigned long g_lastKeepaliveMs = 0;
static CommandSource g_motionSource = CMD_SRC_SERIAL;
static bool g_wsMotionArmed = false;

static void trimInPlace(char* s) {
  if (!s) return;
  char* start = s;
  while (*start && isspace((unsigned char)*start)) start++;
  if (start != s) memmove(s, start, strlen(start) + 1);
  size_t n = strlen(s);
  while (n > 0 && isspace((unsigned char)s[n - 1])) {
    s[--n] = '\0';
  }
}

static void toUpperInPlace(char* s) {
  for (; *s; s++) {
    *s = (char)toupper((unsigned char)*s);
  }
}

static void replyLine(ReplyFn reply, const char* line) {
  if (reply && line) reply(line);
}

void commandsBegin() {
  g_lastKeepaliveMs = millis();
  g_wsMotionArmed = false;
  motorStop();
}

void commandsFormatStatus(char* out, size_t outSize) {
  char bat[16];
  if (batteryPresent()) {
    snprintf(bat, sizeof(bat), "%.2fV", batteryVolts());
  } else {
    snprintf(bat, sizeof(bat), "n/a");
  }
  snprintf(out, outSize, "STATUS: %s DEPTH: %.1f ft SRC: %s ENC: %s BAT: %s WS: %u",
           motorStateName(),
           depthFeet(),
           depthSourceName(),
           depthEncoderPresent() ? "YES" : "NO",
           bat,
           (unsigned)wsClientCount());
}

void commandsFormatTelemetry(char* out, size_t outSize) {
  if (batteryPresent()) {
    snprintf(out, outSize,
             "{\"t\":\"st\",\"m\":\"%s\",\"d\":%.2f,\"src\":\"%s\",\"enc\":%s,\"bat\":%.2f,\"ws\":%u}",
             motorStateName(),
             depthFeet(),
             depthSourceName(),
             depthEncoderPresent() ? "true" : "false",
             batteryVolts(),
             (unsigned)wsClientCount());
  } else {
    snprintf(out, outSize,
             "{\"t\":\"st\",\"m\":\"%s\",\"d\":%.2f,\"src\":\"%s\",\"enc\":%s,\"bat\":null,\"ws\":%u}",
             motorStateName(),
             depthFeet(),
             depthSourceName(),
             depthEncoderPresent() ? "true" : "false",
             (unsigned)wsClientCount());
  }
}

void commandsHandle(const char* raw, CommandSource source, ReplyFn reply) {
  char command[48];
  if (!raw) return;
  strncpy(command, raw, sizeof(command) - 1);
  command[sizeof(command) - 1] = '\0';
  trimInPlace(command);
  toUpperInPlace(command);
  if (command[0] == '\0') return;

  Serial.print("Received command: ");
  Serial.println(command);

  if (strcmp(command, "UP") == 0) {
    motorUp();
    g_lastKeepaliveMs = millis();
    g_motionSource = source;
    g_wsMotionArmed = (source == CMD_SRC_WS);
    replyLine(reply, "OK: UP");
  } else if (strcmp(command, "DOWN") == 0) {
    motorDown();
    g_lastKeepaliveMs = millis();
    g_motionSource = source;
    g_wsMotionArmed = (source == CMD_SRC_WS);
    replyLine(reply, "OK: DOWN");
  } else if (strcmp(command, "STOP") == 0) {
    motorStop();
    g_wsMotionArmed = false;
    replyLine(reply, "OK: STOP");
  } else if (strcmp(command, "STATUS") == 0) {
    char line[128];
    commandsFormatStatus(line, sizeof(line));
    replyLine(reply, line);
  } else if (strcmp(command, "CALIBRATE") == 0 || strcmp(command, "ZERO") == 0 ||
             strcmp(command, "RESET_DEPTH") == 0) {
    depthCalibrate();
    replyLine(reply, "CALIBRATE: ZERO");
  } else if (strcmp(command, "PING") == 0) {
    replyLine(reply, "OK: PONG");
  } else if (strcmp(command, "HELP") == 0) {
    replyLine(reply, "Commands: UP, DOWN, STOP, STATUS, CALIBRATE, ZERO, RESET_DEPTH, PING, HELP");
  } else {
    char line[80];
    snprintf(line, sizeof(line), "UNKNOWN COMMAND: %s", command);
    replyLine(reply, line);
  }
}

void commandsOnWsDisconnect() {
  // Any phone drop must halt the motor immediately.
  if (motorIsRunning() || g_wsMotionArmed) {
    motorStop();
    g_wsMotionArmed = false;
    Serial.println("WebSocket disconnect: STOP");
  } else {
    motorStop();
  }
}

void commandsWatchdog() {
  if (!motorIsRunning()) {
    g_wsMotionArmed = false;
    return;
  }

  // Serial Monitor bench tests latch until STOP, a new command, or a later
  // WebSocket session takes over. Phone control always uses the 500 ms timeout.
  if (g_motionSource == CMD_SRC_SERIAL && !g_wsMotionArmed) {
    return;
  }

  if (millis() - g_lastKeepaliveMs > COMMAND_TIMEOUT_MS) {
    Serial.println("Safety timeout: stopping motor");
    motorStop();
    g_wsMotionArmed = false;
  }
}
