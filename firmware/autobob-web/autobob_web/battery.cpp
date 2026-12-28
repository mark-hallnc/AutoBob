#include "battery.h"

#include "config.h"
#include "pins.h"

static bool g_present = false;
static float g_volts = 0.0f;
static unsigned long g_lastPollMs = 0;

void batteryBegin() {
  g_present = false;
  g_volts = 0.0f;
  g_lastPollMs = 0;
  if (pinEnabled(BATTERY_ADC_PIN)) {
    pinMode(BATTERY_ADC_PIN, INPUT);
    analogReadResolution(12);
  }
}

void batteryUpdate() {
  if (!pinEnabled(BATTERY_ADC_PIN)) {
    g_present = false;
    return;
  }

  unsigned long now = millis();
  if (g_lastPollMs != 0 && (now - g_lastPollMs < BATTERY_POLL_MS)) {
    return;
  }
  g_lastPollMs = now;

  uint32_t sumMv = 0;
  for (int i = 0; i < BATTERY_ADC_SAMPLES; i++) {
    sumMv += analogReadMilliVolts(BATTERY_ADC_PIN);
  }
  float adcVolts = (sumMv / (float)BATTERY_ADC_SAMPLES) / 1000.0f;
  float volts = adcVolts * BATTERY_DIVIDER_RATIO;
  if (volts < BATTERY_MIN_VALID_VOLTS) {
    g_present = false;
    g_volts = 0.0f;
    return;
  }
  g_present = true;
  g_volts = volts;
}

bool batteryPresent() {
  return g_present;
}

float batteryVolts() {
  return g_volts;
}
