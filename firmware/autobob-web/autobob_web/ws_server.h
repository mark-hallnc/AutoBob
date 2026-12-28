#pragma once

#include <Arduino.h>

static const uint8_t WS_MAX_CLIENTS = 4;
static const size_t WS_MAX_PAYLOAD = 1024;

typedef void (*WsMessageHandler)(uint8_t clientId, const char* msg);
typedef void (*WsEventHandler)(uint8_t clientId);

void wsBegin(uint16_t port);
void wsLoop();
void wsBroadcast(const char* msg);
void wsSend(uint8_t clientId, const char* msg);
uint8_t wsClientCount();
void wsOnMessage(WsMessageHandler handler);
void wsOnConnect(WsEventHandler handler);
void wsOnDisconnect(WsEventHandler handler);
