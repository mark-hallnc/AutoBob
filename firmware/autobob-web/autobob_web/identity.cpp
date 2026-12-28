#include "identity.h"

#include <Preferences.h>
#include <WiFi.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "config.h"

static uint8_t g_mac[6] = {0};
static char g_id[5] = "0000";
static char g_name[FLEET_NAME_MAX + 1] = "AutoBob";
static char g_ssid[33] = "AutoBob";
static char g_hostname[24] = "autobob";

static void sanitizeName(const char* in, char* out, size_t outSize) {
  size_t n = 0;
  if (!in) {
    out[0] = '\0';
    return;
  }
  while (*in && isspace((unsigned char)*in)) in++;
  while (*in && n + 1 < outSize && n < FLEET_NAME_MAX) {
    char c = *in++;
    if (c == '"' || c == '\\' || c < 32) continue;
    out[n++] = c;
  }
  while (n > 0 && isspace((unsigned char)out[n - 1])) n--;
  out[n] = '\0';
}

void identityFormatDefaultName(char* out, size_t outSize) {
  snprintf(out, outSize, "%s-%s", WIFI_AP_SSID_PREFIX, g_id);
}

void identityBegin() {
  WiFi.macAddress(g_mac);
  snprintf(g_id, sizeof(g_id), "%02X%02X", g_mac[4], g_mac[5]);

  char defaultName[FLEET_NAME_MAX + 1];
  identityFormatDefaultName(defaultName, sizeof(defaultName));

  Preferences prefs;
  prefs.begin("autobob", true);
  String stored = prefs.getString("name", defaultName);
  prefs.end();

  sanitizeName(stored.c_str(), g_name, sizeof(g_name));
  if (g_name[0] == '\0') {
    strncpy(g_name, defaultName, sizeof(g_name) - 1);
    g_name[sizeof(g_name) - 1] = '\0';
  }

  if (strlen(WIFI_AP_SSID_OVERRIDE) > 0) {
    strncpy(g_ssid, WIFI_AP_SSID_OVERRIDE, sizeof(g_ssid) - 1);
    g_ssid[sizeof(g_ssid) - 1] = '\0';
  } else {
    snprintf(g_ssid, sizeof(g_ssid), "%s-%s", WIFI_AP_SSID_PREFIX, g_id);
  }

  snprintf(g_hostname, sizeof(g_hostname), "%s-%c%c%c%c",
           AUTOBOB_HOSTNAME_PREFIX,
           (char)tolower(g_id[0]),
           (char)tolower(g_id[1]),
           (char)tolower(g_id[2]),
           (char)tolower(g_id[3]));
}

const uint8_t* identityMac() { return g_mac; }
const char* identityId() { return g_id; }
const char* identityName() { return g_name; }
const char* identitySsid() { return g_ssid; }
const char* identityHostname() { return g_hostname; }

bool identitySetName(const char* name) {
  char clean[FLEET_NAME_MAX + 1];
  sanitizeName(name, clean, sizeof(clean));
  if (clean[0] == '\0') return false;

  Preferences prefs;
  prefs.begin("autobob", false);
  prefs.putString("name", clean);
  prefs.end();

  strncpy(g_name, clean, sizeof(g_name) - 1);
  g_name[sizeof(g_name) - 1] = '\0';
  return true;
}
