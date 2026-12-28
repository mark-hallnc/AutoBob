#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <esp_wifi.h>

#include "config.h"
#include "pins.h"
#include "motor.h"
#include "depth.h"
#include "battery.h"
#include "commands.h"
#include "fleet.h"
#include "identity.h"
#include "ws_server.h"
#include "web_ui.h"

static const IPAddress AP_IP(AUTOBOB_AP_IP_A, AUTOBOB_AP_IP_B, AUTOBOB_AP_IP_C, AUTOBOB_AP_IP_D);
static const IPAddress AP_MASK(255, 255, 255, 0);

WebServer server(HTTP_PORT);
DNSServer dnsServer;

static String serialLine;
static unsigned long lastTelemetryMs = 0;
static unsigned long lastLedMs = 0;
static bool idleLedOn = false;

static void replySerial(const char* line) {
  Serial.println(line);
}

static uint8_t g_replyClient = 0;

static void replyWs(const char* line) {
  wsSend(g_replyClient, line);
  Serial.println(line);
}

static void sendPortal() {
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
  server.send_P(200, "text/html", INDEX_HTML);
}

static void sendRedirectHome() {
  server.sendHeader("Location", String("http://") + AP_IP.toString() + "/", true);
  server.send(302, "text/plain", "Redirecting to AutoBob");
}

static void handleNotFound() {
  sendRedirectHome();
}

static void startAccessPoint() {
  // AP+STA keeps SoftAP, WebSockets, and ESP-NOW on one radio/channel.
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  identityBegin();
  WiFi.softAPConfig(AP_IP, AP_IP, AP_MASK);

  bool ok;
  if (strlen(WIFI_AP_PASSWORD) >= 8) {
    ok = WiFi.softAP(identitySsid(), WIFI_AP_PASSWORD, WIFI_AP_CHANNEL, 0, WIFI_AP_MAX_CLIENTS);
  } else {
    ok = WiFi.softAP(identitySsid(), nullptr, WIFI_AP_CHANNEL, 0, WIFI_AP_MAX_CLIENTS);
  }
  esp_wifi_set_channel(WIFI_AP_CHANNEL, WIFI_SECOND_CHAN_NONE);

  Serial.print("Wi-Fi AP ");
  Serial.print(identitySsid());
  Serial.println(ok ? " started" : " FAILED");
  Serial.print("Unit ID ");
  Serial.print(identityId());
  Serial.print(" name ");
  Serial.println(identityName());
  Serial.print("Open http://");
  Serial.println(AP_IP);
  Serial.print("or http://");
  Serial.print(identityHostname());
  Serial.println(".local");
}

static void startMdns() {
  if (MDNS.begin(identityHostname())) {
    MDNS.addService("http", "tcp", HTTP_PORT);
    Serial.print("mDNS: http://");
    Serial.print(identityHostname());
    Serial.println(".local");
  } else {
    Serial.println("mDNS failed to start");
  }
}

static void startHttp() {
  server.on("/", HTTP_GET, sendPortal);
  server.on("/index.html", HTTP_GET, sendPortal);
  server.on("/hotspot-detect.html", HTTP_GET, sendPortal);
  server.on("/library/test/success.html", HTTP_GET, sendPortal);
  server.on("/generate_204", HTTP_GET, sendRedirectHome);
  server.on("/gen_204", HTTP_GET, sendRedirectHome);
  server.on("/ncsi.txt", HTTP_GET, sendRedirectHome);
  server.on("/connecttest.txt", HTTP_GET, sendRedirectHome);
  server.on("/canonical.html", HTTP_GET, sendRedirectHome);
  server.on("/success.txt", HTTP_GET, sendRedirectHome);
  server.on("/redirect", HTTP_GET, sendRedirectHome);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started on port 80");
}

static void handleSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n') {
      commandsHandle(serialLine.c_str(), CMD_SRC_SERIAL, replySerial);
      serialLine = "";
    } else if (c != '\r' && serialLine.length() < 80) {
      serialLine += c;
    }
  }
}

static void onWsMessage(uint8_t clientId, const char* msg) {
  g_replyClient = clientId;
  commandsHandle(msg, CMD_SRC_WS, replyWs);
}

static void onWsConnect(uint8_t clientId) {
  Serial.print("WebSocket client connected: ");
  Serial.println(clientId);
  char telemetry[1024];
  commandsFormatTelemetry(telemetry, sizeof(telemetry));
  wsSend(clientId, telemetry);
}

static void onWsDisconnect(uint8_t clientId) {
  Serial.print("WebSocket client disconnected: ");
  Serial.println(clientId);
  commandsOnWsDisconnect();
  wsBroadcast("Safety stop: WebSocket disconnect");
}

static void publishTelemetry() {
  unsigned long now = millis();
  if (now - lastTelemetryMs < TELEMETRY_INTERVAL_MS) return;
  lastTelemetryMs = now;
  if (wsClientCount() == 0) return;
  char telemetry[1024];
  commandsFormatTelemetry(telemetry, sizeof(telemetry));
  wsBroadcast(telemetry);
}

static void updateIdleLed() {
  if (motorIsRunning()) return;
  unsigned long now = millis();
  if (now - lastLedMs < 800) return;
  lastLedMs = now;
  idleLedOn = !idleLedOn;
  motorSetLed(idleLedOn);
}

void setup() {
  Serial.begin(115200);
  unsigned long serialWait = millis();
  while (!Serial && (millis() - serialWait < 1500)) {
    delay(10);
  }

  motorBegin();
  depthBegin();
  batteryBegin();
  commandsBegin();

  Serial.println();
  Serial.println("AutoBob ESP32 Wi-Fi firmware");
  Serial.print("Depth source: ");
  Serial.println(depthSourceName());
  Serial.println("Commands: UP, DOWN, STOP, STATUS, CALIBRATE, RENAME, ALL_STOP");

  startAccessPoint();
  dnsServer.start(53, "*", AP_IP);
  startMdns();
  startHttp();
  fleetBegin();

  wsOnMessage(onWsMessage);
  wsOnConnect(onWsConnect);
  wsOnDisconnect(onWsDisconnect);
  wsBegin(WS_PORT);
  Serial.println("WebSocket server started on port 81");
  Serial.println("AutoBob ready");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
  wsLoop();
  handleSerial();
  depthUpdate();
  batteryUpdate();
  motorPollFault();
  fleetLoop();
  commandsWatchdog();
  publishTelemetry();
  updateIdleLed();
}
