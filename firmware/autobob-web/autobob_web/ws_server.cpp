#include "ws_server.h"

#include <WiFi.h>
#include <string.h>

#include "sha1_b64.h"

enum WsPhase : uint8_t {
  WS_FREE = 0,
  WS_HANDSHAKE = 1,
  WS_OPEN = 2
};

struct WsClient {
  WiFiClient tcp;
  WsPhase phase;
  char hsBuf[768];
  size_t hsLen;
  uint8_t frame[WS_MAX_PAYLOAD + 16];
  size_t frameLen;
  unsigned long startedMs;
};

static WiFiServer g_server(81);
static WsClient g_clients[WS_MAX_CLIENTS];
static WsMessageHandler g_onMessage = nullptr;
static WsEventHandler g_onConnect = nullptr;
static WsEventHandler g_onDisconnect = nullptr;

static void closeClient(uint8_t id, bool notify) {
  if (id >= WS_MAX_CLIENTS) return;
  WsClient& c = g_clients[id];
  bool wasOpen = (c.phase == WS_OPEN);
  if (c.tcp) {
    c.tcp.stop();
  }
  c.phase = WS_FREE;
  c.hsLen = 0;
  c.frameLen = 0;
  if (notify && wasOpen && g_onDisconnect) {
    g_onDisconnect(id);
  }
}

static bool sendRaw(WiFiClient& tcp, const uint8_t* data, size_t len) {
  if (!tcp || !tcp.connected()) return false;
  size_t written = tcp.write(data, len);
  return written == len;
}

static bool sendFrame(WiFiClient& tcp, uint8_t opcode, const uint8_t* payload, size_t len) {
  if (len > WS_MAX_PAYLOAD) return false;
  uint8_t hdr[4];
  size_t hdrLen = 2;
  hdr[0] = 0x80 | (opcode & 0x0F);
  if (len < 126) {
    hdr[1] = (uint8_t)len;
  } else {
    hdr[1] = 126;
    hdr[2] = (uint8_t)((len >> 8) & 0xFF);
    hdr[3] = (uint8_t)(len & 0xFF);
    hdrLen = 4;
  }
  if (!sendRaw(tcp, hdr, hdrLen)) return false;
  if (len == 0) return true;
  return sendRaw(tcp, payload, len);
}

static bool headerComplete(const char* buf, size_t len) {
  if (len < 4) return false;
  for (size_t i = 3; i < len; i++) {
    if (buf[i - 3] == '\r' && buf[i - 2] == '\n' && buf[i - 1] == '\r' && buf[i] == '\n') {
      return true;
    }
  }
  return false;
}

static bool extractWsKey(const char* req, char* keyOut, size_t keyOutSize) {
  const char* p = strstr(req, "Sec-WebSocket-Key:");
  if (!p) p = strstr(req, "Sec-WebSocket-Key: ");
  if (!p) return false;
  p = strchr(p, ':');
  if (!p) return false;
  p++;
  while (*p == ' ') p++;
  size_t n = 0;
  while (*p && *p != '\r' && *p != '\n' && n + 1 < keyOutSize) {
    keyOut[n++] = *p++;
  }
  keyOut[n] = '\0';
  return n > 0;
}

static bool finishHandshake(uint8_t id) {
  WsClient& c = g_clients[id];
  c.hsBuf[c.hsLen] = '\0';
  char key[64];
  if (!extractWsKey(c.hsBuf, key, sizeof(key))) {
    return false;
  }
  char accept[40];
  autobob_crypto::websocketAccept(key, accept, sizeof(accept));

  char resp[192];
  int n = snprintf(resp, sizeof(resp),
                   "HTTP/1.1 101 Switching Protocols\r\n"
                   "Upgrade: websocket\r\n"
                   "Connection: Upgrade\r\n"
                   "Sec-WebSocket-Accept: %s\r\n"
                   "\r\n",
                   accept);
  if (n <= 0 || !sendRaw(c.tcp, reinterpret_cast<uint8_t*>(resp), (size_t)n)) {
    return false;
  }
  c.phase = WS_OPEN;
  c.hsLen = 0;
  c.frameLen = 0;
  if (g_onConnect) g_onConnect(id);
  return true;
}

static void handleOpenBytes(uint8_t id) {
  WsClient& c = g_clients[id];
  while (c.tcp.available() > 0) {
    if (c.frameLen >= sizeof(c.frame)) {
      closeClient(id, true);
      return;
    }
    int b = c.tcp.read();
    if (b < 0) break;
    c.frame[c.frameLen++] = (uint8_t)b;

    if (c.frameLen < 2) continue;

    uint8_t opcode = c.frame[0] & 0x0F;
    bool masked = (c.frame[1] & 0x80) != 0;
    uint64_t payloadLen = c.frame[1] & 0x7F;
    size_t hdrLen = 2;
    if (payloadLen == 126) {
      if (c.frameLen < 4) continue;
      payloadLen = ((uint64_t)c.frame[2] << 8) | c.frame[3];
      hdrLen = 4;
    } else if (payloadLen == 127) {
      closeClient(id, true);
      return;
    }
    if (!masked) {
      closeClient(id, true);
      return;
    }
    size_t maskOffset = hdrLen;
    hdrLen += 4;
    if (payloadLen > WS_MAX_PAYLOAD) {
      closeClient(id, true);
      return;
    }
    size_t total = hdrLen + (size_t)payloadLen;
    if (c.frameLen < total) continue;

    uint8_t mask[4] = {
      c.frame[maskOffset],
      c.frame[maskOffset + 1],
      c.frame[maskOffset + 2],
      c.frame[maskOffset + 3]
    };
    char payload[WS_MAX_PAYLOAD + 1];
    for (size_t i = 0; i < (size_t)payloadLen; i++) {
      payload[i] = (char)(c.frame[hdrLen + i] ^ mask[i % 4]);
    }
    payload[payloadLen] = '\0';

    // Shift any extra bytes (usually none).
    size_t extra = c.frameLen - total;
    if (extra > 0) {
      memmove(c.frame, c.frame + total, extra);
    }
    c.frameLen = extra;

    if (opcode == 0x8) {  // close
      sendFrame(c.tcp, 0x8, nullptr, 0);
      closeClient(id, true);
      return;
    }
    if (opcode == 0x9) {  // ping
      sendFrame(c.tcp, 0xA, reinterpret_cast<uint8_t*>(payload), (size_t)payloadLen);
      continue;
    }
    if (opcode == 0xA) {  // pong
      continue;
    }
    if (opcode == 0x1 && g_onMessage) {
      // Trim CR/LF
      while (payloadLen > 0 && (payload[payloadLen - 1] == '\n' || payload[payloadLen - 1] == '\r')) {
        payload[--payloadLen] = '\0';
      }
      g_onMessage(id, payload);
    }
  }
}

void wsBegin(uint16_t port) {
  g_server = WiFiServer(port);
  g_server.begin();
  g_server.setNoDelay(true);
  for (uint8_t i = 0; i < WS_MAX_CLIENTS; i++) {
    g_clients[i].phase = WS_FREE;
    g_clients[i].hsLen = 0;
    g_clients[i].frameLen = 0;
  }
}

void wsOnMessage(WsMessageHandler handler) { g_onMessage = handler; }
void wsOnConnect(WsEventHandler handler) { g_onConnect = handler; }
void wsOnDisconnect(WsEventHandler handler) { g_onDisconnect = handler; }

uint8_t wsClientCount() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < WS_MAX_CLIENTS; i++) {
    if (g_clients[i].phase == WS_OPEN && g_clients[i].tcp.connected()) n++;
  }
  return n;
}

void wsSend(uint8_t clientId, const char* msg) {
  if (clientId >= WS_MAX_CLIENTS || !msg) return;
  WsClient& c = g_clients[clientId];
  if (c.phase != WS_OPEN || !c.tcp.connected()) return;
  sendFrame(c.tcp, 0x1, reinterpret_cast<const uint8_t*>(msg), strlen(msg));
}

void wsBroadcast(const char* msg) {
  if (!msg) return;
  for (uint8_t i = 0; i < WS_MAX_CLIENTS; i++) {
    wsSend(i, msg);
  }
}

void wsLoop() {
#if defined(ESP_ARDUINO_VERSION) && ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  WiFiClient incoming = g_server.accept();
#else
  WiFiClient incoming = g_server.available();
#endif
  if (incoming) {
    int slot = -1;
    for (uint8_t i = 0; i < WS_MAX_CLIENTS; i++) {
      if (g_clients[i].phase == WS_FREE) {
        slot = i;
        break;
      }
    }
    if (slot < 0) {
      incoming.stop();
    } else {
      WsClient& c = g_clients[slot];
      c.tcp = incoming;
      c.tcp.setNoDelay(true);
      c.phase = WS_HANDSHAKE;
      c.hsLen = 0;
      c.frameLen = 0;
      c.startedMs = millis();
    }
  }

  for (uint8_t i = 0; i < WS_MAX_CLIENTS; i++) {
    WsClient& c = g_clients[i];
    if (c.phase == WS_FREE) continue;

    if (!c.tcp.connected()) {
      closeClient(i, true);
      continue;
    }

    if (c.phase == WS_HANDSHAKE) {
      if (millis() - c.startedMs > 3000) {
        closeClient(i, false);
        continue;
      }
      while (c.tcp.available() > 0 && c.hsLen + 1 < sizeof(c.hsBuf)) {
        int b = c.tcp.read();
        if (b < 0) break;
        c.hsBuf[c.hsLen++] = (char)b;
        if (headerComplete(c.hsBuf, c.hsLen)) {
          if (!finishHandshake(i)) {
            closeClient(i, false);
          }
          break;
        }
      }
      if (c.phase == WS_HANDSHAKE && c.hsLen + 1 >= sizeof(c.hsBuf)) {
        closeClient(i, false);
      }
      continue;
    }

    if (c.phase == WS_OPEN) {
      handleOpenBytes(i);
    }
  }
}
