#include "fleet.h"

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "battery.h"
#include "commands.h"
#include "config.h"
#include "depth.h"
#include "identity.h"
#include "motor.h"
#include "ws_server.h"

static const uint8_t FLEET_MAGIC = 0xAB;
static const uint8_t FLEET_VERSION = 1;
static const uint8_t FLEET_MSG_BEACON = 1;
static const uint8_t FLEET_MSG_CMD = 2;

static const uint8_t FLEET_CMD_UP = 1;
static const uint8_t FLEET_CMD_DOWN = 2;
static const uint8_t FLEET_CMD_STOP = 3;
static const uint8_t FLEET_CMD_CAL = 4;
static const uint8_t FLEET_CMD_RENAME = 5;
static const uint8_t FLEET_CMD_ALL_STOP = 6;

static const uint8_t BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

struct __attribute__((packed)) FleetBeacon {
  uint8_t magic;
  uint8_t version;
  uint8_t type;
  uint8_t mac[6];
  char id[5];
  char name[FLEET_NAME_MAX + 1];
  float depth;
  uint8_t motor;
  uint8_t flags;
  float battery;
  uint32_t uptimeSec;
};

struct __attribute__((packed)) FleetCommand {
  uint8_t magic;
  uint8_t version;
  uint8_t type;
  uint8_t targetMac[6];
  uint8_t cmd;
  char name[FLEET_NAME_MAX + 1];
};

struct FleetPeer {
  bool used;
  uint8_t mac[6];
  char id[5];
  char name[FLEET_NAME_MAX + 1];
  float depth;
  uint8_t motor;
  uint8_t flags;
  float battery;
  uint32_t lastSeenMs;
  int8_t rssi;
};

struct PendingCmd {
  bool used;
  uint8_t mac[6];
  FleetCommand pkt;
};

static FleetPeer g_peers[FLEET_MAX_PEERS];
static PendingCmd g_pending[6];
static bool g_ready = false;
static unsigned long g_lastBeaconMs = 0;
static portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;

static bool macEqual(const uint8_t* a, const uint8_t* b) {
  return memcmp(a, b, 6) == 0;
}

static bool macIsBroadcast(const uint8_t* mac) {
  return macEqual(mac, BROADCAST_MAC);
}

static const char* motorName(uint8_t motor) {
  if (motor == 1) return "UP";
  if (motor == 2) return "DOWN";
  return "STOP";
}

static bool ensurePeer(const uint8_t* mac) {
  if (esp_now_is_peer_exist(mac)) return true;
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = WIFI_AP_CHANNEL;
  peer.encrypt = false;
  peer.ifidx = WIFI_IF_AP;
  return esp_now_add_peer(&peer) == ESP_OK;
}

static int findPeerByMac(const uint8_t* mac) {
  for (uint8_t i = 0; i < FLEET_MAX_PEERS; i++) {
    if (g_peers[i].used && macEqual(g_peers[i].mac, mac)) return i;
  }
  return -1;
}

static int findPeerById(const char* id) {
  if (!id) return -1;
  for (uint8_t i = 0; i < FLEET_MAX_PEERS; i++) {
    if (g_peers[i].used && strcasecmp(g_peers[i].id, id) == 0) return i;
  }
  return -1;
}

static int allocPeer() {
  for (uint8_t i = 0; i < FLEET_MAX_PEERS; i++) {
    if (!g_peers[i].used) return i;
  }
  int oldest = 0;
  for (uint8_t i = 1; i < FLEET_MAX_PEERS; i++) {
    if (g_peers[i].lastSeenMs < g_peers[oldest].lastSeenMs) oldest = i;
  }
  return oldest;
}

static void rememberBeacon(const FleetBeacon& beacon, int8_t rssi) {
  if (macEqual(beacon.mac, identityMac())) return;

  int idx = findPeerByMac(beacon.mac);
  if (idx < 0) idx = allocPeer();

  FleetPeer& peer = g_peers[idx];
  peer.used = true;
  memcpy(peer.mac, beacon.mac, 6);
  strncpy(peer.id, beacon.id, sizeof(peer.id) - 1);
  peer.id[sizeof(peer.id) - 1] = '\0';
  strncpy(peer.name, beacon.name, sizeof(peer.name) - 1);
  peer.name[sizeof(peer.name) - 1] = '\0';
  peer.depth = beacon.depth;
  peer.motor = beacon.motor;
  peer.flags = beacon.flags;
  peer.battery = beacon.battery;
  peer.lastSeenMs = millis();
  peer.rssi = rssi;
  ensurePeer(peer.mac);
}

static void queueCommand(const uint8_t* mac, const FleetCommand& pkt) {
  portENTER_CRITICAL(&g_mux);
  for (uint8_t i = 0; i < 6; i++) {
    if (!g_pending[i].used) {
      g_pending[i].used = true;
      memcpy(g_pending[i].mac, mac, 6);
      g_pending[i].pkt = pkt;
      break;
    }
  }
  portEXIT_CRITICAL(&g_mux);
}

static void onEspNowRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (!info || !data || len < 3) return;
  if (data[0] != FLEET_MAGIC || data[1] != FLEET_VERSION) return;

  int8_t rssi = 0;
  if (info->rx_ctrl) rssi = info->rx_ctrl->rssi;

  if (data[2] == FLEET_MSG_BEACON && len >= (int)sizeof(FleetBeacon)) {
    FleetBeacon beacon;
    memcpy(&beacon, data, sizeof(beacon));
    beacon.id[4] = '\0';
    beacon.name[FLEET_NAME_MAX] = '\0';
    rememberBeacon(beacon, rssi);
    return;
  }

  if (data[2] == FLEET_MSG_CMD && len >= (int)sizeof(FleetCommand)) {
    FleetCommand pkt;
    memcpy(&pkt, data, sizeof(pkt));
    pkt.name[FLEET_NAME_MAX] = '\0';
    bool forUs = macIsBroadcast(pkt.targetMac) || macEqual(pkt.targetMac, identityMac());
    if (!forUs) return;
    queueCommand(info->src_addr, pkt);
  }
}

static bool sendPacket(const uint8_t* mac, const void* data, size_t len) {
  if (!g_ready) return false;
  if (!ensurePeer(mac)) return false;
  return esp_now_send(mac, reinterpret_cast<const uint8_t*>(data), len) == ESP_OK;
}

static uint8_t cmdFromName(const char* cmd) {
  if (!cmd) return 0;
  if (strcmp(cmd, "UP") == 0) return FLEET_CMD_UP;
  if (strcmp(cmd, "DOWN") == 0) return FLEET_CMD_DOWN;
  if (strcmp(cmd, "STOP") == 0) return FLEET_CMD_STOP;
  if (strcmp(cmd, "CALIBRATE") == 0 || strcmp(cmd, "CAL") == 0 ||
      strcmp(cmd, "ZERO") == 0 || strcmp(cmd, "RESET_DEPTH") == 0) {
    return FLEET_CMD_CAL;
  }
  if (strcmp(cmd, "RENAME") == 0) return FLEET_CMD_RENAME;
  if (strcmp(cmd, "ALL_STOP") == 0) return FLEET_CMD_ALL_STOP;
  return 0;
}

static const char* nameFromCmd(uint8_t cmd) {
  switch (cmd) {
    case FLEET_CMD_UP: return "UP";
    case FLEET_CMD_DOWN: return "DOWN";
    case FLEET_CMD_STOP: return "STOP";
    case FLEET_CMD_CAL: return "CALIBRATE";
    case FLEET_CMD_ALL_STOP: return "STOP";
    default: return "";
  }
}

static void sendBeacon() {
  FleetBeacon beacon = {};
  beacon.magic = FLEET_MAGIC;
  beacon.version = FLEET_VERSION;
  beacon.type = FLEET_MSG_BEACON;
  memcpy(beacon.mac, identityMac(), 6);
  strncpy(beacon.id, identityId(), sizeof(beacon.id) - 1);
  strncpy(beacon.name, identityName(), sizeof(beacon.name) - 1);
  beacon.depth = depthFeet();
  beacon.motor = (uint8_t)motorState();
  beacon.flags = 0;
  if (depthEncoderPresent()) beacon.flags |= 0x01;
  if (batteryPresent()) beacon.flags |= 0x02;
  beacon.battery = batteryPresent() ? batteryVolts() : 0.0f;
  beacon.uptimeSec = millis() / 1000UL;
  sendPacket(BROADCAST_MAC, &beacon, sizeof(beacon));
}

static void applyPending() {
  for (uint8_t i = 0; i < 6; i++) {
    FleetCommand pkt;
    bool have = false;
    portENTER_CRITICAL(&g_mux);
    if (g_pending[i].used) {
      pkt = g_pending[i].pkt;
      g_pending[i].used = false;
      have = true;
    }
    portEXIT_CRITICAL(&g_mux);
    if (!have) continue;

    if (pkt.cmd == FLEET_CMD_RENAME) {
      identitySetName(pkt.name);
      continue;
    }
    const char* name = nameFromCmd(pkt.cmd);
    if (name[0] != '\0') {
      commandsApplyLocal(name, CMD_SRC_ESPNOW, nullptr);
    }
  }
}

static void expirePeers() {
  unsigned long now = millis();
  for (uint8_t i = 0; i < FLEET_MAX_PEERS; i++) {
    if (!g_peers[i].used) continue;
    if (now - g_peers[i].lastSeenMs > FLEET_FORGET_MS) {
      g_peers[i].used = false;
    }
  }
}

void fleetBegin() {
  memset(g_peers, 0, sizeof(g_peers));
  memset(g_pending, 0, sizeof(g_pending));
  g_ready = false;

  esp_wifi_set_channel(WIFI_AP_CHANNEL, WIFI_SECOND_CHAN_NONE);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }
  if (esp_now_register_recv_cb(onEspNowRecv) != ESP_OK) {
    Serial.println("ESP-NOW recv callback failed");
    return;
  }
  if (!ensurePeer(BROADCAST_MAC)) {
    Serial.println("ESP-NOW broadcast peer failed");
    return;
  }

  g_ready = true;
  g_lastBeaconMs = 0;
  Serial.print("ESP-NOW fleet ready on channel ");
  Serial.println(WIFI_AP_CHANNEL);
}

void fleetLoop() {
  applyPending();
  expirePeers();
  if (!g_ready) return;
  unsigned long now = millis();
  if (g_lastBeaconMs == 0 || now - g_lastBeaconMs >= FLEET_BEACON_MS) {
    g_lastBeaconMs = now;
    sendBeacon();
  }
}

bool fleetReady() {
  return g_ready;
}

uint8_t fleetOnlineCount() {
  uint8_t n = 1;
  unsigned long now = millis();
  for (uint8_t i = 0; i < FLEET_MAX_PEERS; i++) {
    if (g_peers[i].used && (now - g_peers[i].lastSeenMs) <= FLEET_STALE_MS) n++;
  }
  return n;
}

bool fleetIsSelfId(const char* id) {
  return id && strcasecmp(id, identityId()) == 0;
}

bool fleetRelayCommand(const char* targetId, const char* cmd, const char* extra) {
  uint8_t code = cmdFromName(cmd);
  if (code == 0) return false;

  FleetCommand pkt = {};
  pkt.magic = FLEET_MAGIC;
  pkt.version = FLEET_VERSION;
  pkt.type = FLEET_MSG_CMD;
  pkt.cmd = code;
  if (extra) {
    strncpy(pkt.name, extra, sizeof(pkt.name) - 1);
  }

  if (!targetId || targetId[0] == '\0' || strcasecmp(targetId, "ALL") == 0 || code == FLEET_CMD_ALL_STOP) {
    memcpy(pkt.targetMac, BROADCAST_MAC, 6);
    if (code != FLEET_CMD_ALL_STOP) {
      commandsApplyLocal(cmd, CMD_SRC_WS, nullptr);
    }
    return sendPacket(BROADCAST_MAC, &pkt, sizeof(pkt));
  }

  if (fleetIsSelfId(targetId)) {
    if (code == FLEET_CMD_RENAME) return identitySetName(extra);
    commandsApplyLocal(nameFromCmd(code), CMD_SRC_WS, nullptr);
    return true;
  }

  int idx = findPeerById(targetId);
  if (idx < 0) return false;
  memcpy(pkt.targetMac, g_peers[idx].mac, 6);
  return sendPacket(g_peers[idx].mac, &pkt, sizeof(pkt));
}

void fleetBroadcastAllStop() {
  commandsApplyLocal("STOP", CMD_SRC_WS, nullptr);
  FleetCommand pkt = {};
  pkt.magic = FLEET_MAGIC;
  pkt.version = FLEET_VERSION;
  pkt.type = FLEET_MSG_CMD;
  memcpy(pkt.targetMac, BROADCAST_MAC, 6);
  pkt.cmd = FLEET_CMD_ALL_STOP;
  sendPacket(BROADCAST_MAC, &pkt, sizeof(pkt));
}

void fleetFormatJson(char* out, size_t outSize) {
  unsigned long now = millis();
  size_t used = 0;
  int n = snprintf(out, outSize,
                   "{\"t\":\"st\",\"id\":\"%s\",\"name\":\"%s\",\"m\":\"%s\",\"d\":%.2f,\"src\":\"%s\",\"enc\":%s,\"bat\":",
                   identityId(),
                   identityName(),
                   motorStateName(),
                   depthFeet(),
                   depthSourceName(),
                   depthEncoderPresent() ? "true" : "false");
  if (n < 0) {
    out[0] = '\0';
    return;
  }
  used = (size_t)n;
  if (batteryPresent()) {
    n = snprintf(out + used, outSize - used, "%.2f", batteryVolts());
  } else {
    n = snprintf(out + used, outSize - used, "null");
  }
  if (n < 0) return;
  used += (size_t)n;

  n = snprintf(out + used, outSize - used, ",\"ws\":%u,\"fleet\":[", (unsigned)wsClientCount());
  if (n < 0) return;
  used += (size_t)n;

  n = snprintf(out + used, outSize - used,
               "{\"id\":\"%s\",\"name\":\"%s\",\"d\":%.2f,\"m\":\"%s\",\"src\":\"%s\",\"online\":true,\"stale\":false,\"self\":true,\"age\":0}",
               identityId(), identityName(), depthFeet(), motorStateName(), depthSourceName());
  if (n < 0) return;
  used += (size_t)n;

  for (uint8_t i = 0; i < FLEET_MAX_PEERS; i++) {
    if (!g_peers[i].used) continue;
    unsigned long age = now - g_peers[i].lastSeenMs;
    bool online = age <= FLEET_STALE_MS;
    n = snprintf(out + used, outSize - used,
                 ",{\"id\":\"%s\",\"name\":\"%s\",\"d\":%.2f,\"m\":\"%s\",\"src\":\"%s\",\"online\":%s,\"stale\":%s,\"self\":false,\"age\":%lu}",
                 g_peers[i].id,
                 g_peers[i].name,
                 g_peers[i].depth,
                 motorName(g_peers[i].motor),
                 (g_peers[i].flags & 0x01) ? "encoder" : "time",
                 online ? "true" : "false",
                 online ? "false" : "true",
                 age);
    if (n < 0 || used + (size_t)n >= outSize) break;
    used += (size_t)n;
  }

  snprintf(out + used, outSize - used, "]}");
}

void fleetFormatStatus(char* out, size_t outSize) {
  snprintf(out, outSize, "FLEET: self %s \"%s\" peers online %u",
           identityId(), identityName(), (unsigned)(fleetOnlineCount() - 1));
}
