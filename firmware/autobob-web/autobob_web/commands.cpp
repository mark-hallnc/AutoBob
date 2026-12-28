#include "commands.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "battery.h"
#include "config.h"
#include "depth.h"
#include "fleet.h"
#include "identity.h"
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

static bool looksLikeId(const char* token) {
  if (!token || strlen(token) != FLEET_ID_LEN) return false;
  for (uint8_t i = 0; i < FLEET_ID_LEN; i++) {
    if (!isxdigit((unsigned char)token[i])) return false;
  }
  return true;
}

static void splitFirstToken(char* line, char* first, size_t firstSize, char** rest) {
  trimInPlace(line);
  size_t n = 0;
  while (line[n] && !isspace((unsigned char)line[n]) && n + 1 < firstSize) {
    first[n] = line[n];
    n++;
  }
  first[n] = '\0';
  char* p = line + n;
  while (*p && isspace((unsigned char)*p)) p++;
  *rest = p;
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
  snprintf(out, outSize, "STATUS: %s DEPTH: %.1f ft SRC: %s ENC: %s BAT: %s FAULT: %s WS: %u ID: %s NAME: %s FLEET: %u",
           motorStateName(),
           depthFeet(),
           depthSourceName(),
           depthEncoderPresent() ? "YES" : "NO",
           bat,
           motorFault() ? "YES" : "NO",
           (unsigned)wsClientCount(),
           identityId(),
           identityName(),
           (unsigned)fleetOnlineCount());
}

void commandsFormatTelemetry(char* out, size_t outSize) {
  fleetFormatJson(out, outSize);
}

void commandsApplyLocal(const char* raw, CommandSource source, ReplyFn reply) {
  char command[24];
  if (!raw) return;
  strncpy(command, raw, sizeof(command) - 1);
  command[sizeof(command) - 1] = '\0';
  trimInPlace(command);
  toUpperInPlace(command);
  if (command[0] == '\0') return;

  if (strcmp(command, "UP") == 0) {
    motorUp();
    g_lastKeepaliveMs = millis();
    g_motionSource = source;
    g_wsMotionArmed = (source == CMD_SRC_WS || source == CMD_SRC_ESPNOW);
    replyLine(reply, "OK: UP");
  } else if (strcmp(command, "DOWN") == 0) {
    motorDown();
    g_lastKeepaliveMs = millis();
    g_motionSource = source;
    g_wsMotionArmed = (source == CMD_SRC_WS || source == CMD_SRC_ESPNOW);
    replyLine(reply, "OK: DOWN");
  } else if (strcmp(command, "STOP") == 0) {
    motorStop();
    g_wsMotionArmed = false;
    replyLine(reply, "OK: STOP");
  } else if (strcmp(command, "CALIBRATE") == 0 || strcmp(command, "CAL") == 0 ||
             strcmp(command, "ZERO") == 0 || strcmp(command, "RESET_DEPTH") == 0) {
    depthCalibrate();
    replyLine(reply, "CALIBRATE: ZERO");
  }
}

void commandsHandle(const char* raw, CommandSource source, ReplyFn reply) {
  char line[96];
  if (!raw) return;
  strncpy(line, raw, sizeof(line) - 1);
  line[sizeof(line) - 1] = '\0';
  trimInPlace(line);
  if (line[0] == '\0') return;

  Serial.print("Received command: ");
  Serial.println(line);

  char verb[24];
  char* rest = nullptr;
  splitFirstToken(line, verb, sizeof(verb), &rest);
  toUpperInPlace(verb);

  if (strcmp(verb, "ALL_STOP") == 0 || strcmp(verb, "ALLSTOP") == 0) {
    fleetBroadcastAllStop();
    replyLine(reply, "OK: ALL_STOP");
    return;
  }

  if (strcmp(verb, "RENAME") == 0) {
    char target[8] = "";
    char* name = rest;
    char maybeId[8];
    char* afterId = nullptr;
    if (rest && rest[0]) {
      char restCopy[80];
      strncpy(restCopy, rest, sizeof(restCopy) - 1);
      restCopy[sizeof(restCopy) - 1] = '\0';
      splitFirstToken(restCopy, maybeId, sizeof(maybeId), &afterId);
      if (looksLikeId(maybeId) && afterId && afterId[0]) {
        strncpy(target, maybeId, sizeof(target) - 1);
        name = rest + (afterId - restCopy);
        while (*name && isspace((unsigned char)*name)) name++;
      }
    }
    if (!name || !name[0]) {
      replyLine(reply, "RENAME needs a name");
      return;
    }
    if (target[0] == '\0' || fleetIsSelfId(target)) {
      if (identitySetName(name)) {
        char ok[48];
        snprintf(ok, sizeof(ok), "OK: RENAME %s", identityName());
        replyLine(reply, ok);
      } else {
        replyLine(reply, "RENAME failed");
      }
    } else if (fleetRelayCommand(target, "RENAME", name)) {
      replyLine(reply, "OK: RENAME");
    } else {
      replyLine(reply, "UNKNOWN UNIT");
    }
    return;
  }

  char target[8] = "";
  if (rest && looksLikeId(rest)) {
    strncpy(target, rest, 4);
    target[4] = '\0';
  }

  bool targetedRemote = target[0] && !fleetIsSelfId(target);

  if (strcmp(verb, "UP") == 0 || strcmp(verb, "DOWN") == 0 || strcmp(verb, "STOP") == 0 ||
      strcmp(verb, "CALIBRATE") == 0 || strcmp(verb, "CAL") == 0 ||
      strcmp(verb, "ZERO") == 0 || strcmp(verb, "RESET_DEPTH") == 0) {
    if (targetedRemote) {
      if (fleetRelayCommand(target, verb, nullptr)) {
        char ok[32];
        snprintf(ok, sizeof(ok), "OK: %s %s", verb, target);
        replyLine(reply, ok);
      } else {
        replyLine(reply, "UNKNOWN UNIT");
      }
    } else {
      commandsApplyLocal(verb, source, reply);
    }
    return;
  }

  if (strcmp(verb, "STATUS") == 0) {
    char status[192];
    commandsFormatStatus(status, sizeof(status));
    replyLine(reply, status);
  } else if (strcmp(verb, "FLEET") == 0) {
    char status[96];
    fleetFormatStatus(status, sizeof(status));
    replyLine(reply, status);
  } else if (strcmp(verb, "PING") == 0) {
    replyLine(reply, "OK: PONG");
  } else if (strcmp(verb, "HELP") == 0) {
    replyLine(reply, "Commands: UP, DOWN, STOP, STATUS, CALIBRATE, RENAME, ALL_STOP, FLEET, HELP");
  } else {
    char unknown[80];
    snprintf(unknown, sizeof(unknown), "UNKNOWN COMMAND: %s", verb);
    replyLine(reply, unknown);
  }
}

void commandsOnWsDisconnect() {
  fleetBroadcastAllStop();
  g_wsMotionArmed = false;
  Serial.println("WebSocket disconnect: ALL_STOP");
}

void commandsWatchdog() {
  if (!motorIsRunning()) {
    g_wsMotionArmed = false;
    return;
  }

  // Serial Monitor bench tests latch until STOP. Phone and ESP-NOW hold
  // commands always use the 500 ms timeout on this unit.
  if (g_motionSource == CMD_SRC_SERIAL && !g_wsMotionArmed) {
    return;
  }

  if (millis() - g_lastKeepaliveMs > COMMAND_TIMEOUT_MS) {
    Serial.println("Safety timeout: stopping motor");
    motorStop();
    g_wsMotionArmed = false;
  }
}
