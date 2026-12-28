#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>

#include "config.h"
#include "pins.h"
#include "motor.h"
#include "depth.h"
#include "battery.h"
#include "commands.h"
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

static void usbLog(const char* line) {
  Serial.println(line);
}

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
  String host = server.hostHeader();
  if (host.length() == 0 || host == AP_IP.toString() || host == String(AUTOBOB_HOSTNAME) + ".local") {
    sendRedirectHome();
    return;
  }
  sendRedirectHome();
}

static void startAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  WiFi.softAPConfig(AP_IP, AP_IP, AP_MASK);

  bool ok;
  if (strlen(WIFI_AP_PASSWORD) >= 8) {
    ok = WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASSWORD, WIFI_AP_CHANNEL, 0, WIFI_AP_MAX_CLIENTS);
  } else {
    ok = WiFi.softAP(WIFI_AP_SSID, nullptr, WIFI_AP_CHANNEL, 0, WIFI_AP_MAX_CLIENTS);
  }

  Serial.print("Wi-Fi AP ");
  Serial.print(WIFI_AP_SSID);
  Serial.println(ok ? " started" : " FAILED");
  Serial.print("Open http://");
  Serial.println(AP_IP);
  Serial.print("or http://");
  Serial.print(AUTOBOB_HOSTNAME);
  Serial.println(".local");
}

static void startMdns() {
  if (MDNS.begin(AUTOBOB_HOSTNAME)) {
    MDNS.addService("http", "tcp", HTTP_PORT);
    Serial.println("mDNS: http://autobob.local");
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
    } else if (c != '\r' && serialLine.length() < 64) {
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
  char telemetry[192];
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
  char telemetry[192];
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
  Serial.println("Commands: UP, DOWN, STOP, STATUS, CALIBRATE");

  startAccessPoint();
  dnsServer.start(53, "*", AP_IP);
  startMdns();
  startHttp();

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
  commandsWatchdog();
  publishTelemetry();
  updateIdleLed();
}
