#pragma once

// AutoBob Wi-Fi firmware configuration.
// Change board pins in pins.h. Everything else lives here.

// -------------------- Board selection --------------------
// Default target is the Seeed Studio XIAO ESP32C3.
// For a classic ESP32 DevKit, comment the XIAO line and uncomment DEVKIT.
// PlatformIO's esp32dev environment defines AUTOBOB_FORCE_DEVKIT automatically.
#if defined(AUTOBOB_FORCE_DEVKIT)
#define AUTOBOB_BOARD_ESP32_DEVKIT 1
#else
#define AUTOBOB_BOARD_XIAO_ESP32C3 1
// #define AUTOBOB_BOARD_ESP32_DEVKIT 1
#endif

#if defined(AUTOBOB_BOARD_XIAO_ESP32C3) && defined(AUTOBOB_BOARD_ESP32_DEVKIT)
#error "Select only one AUTOBOB_BOARD_* in config.h"
#endif

#if !defined(AUTOBOB_BOARD_XIAO_ESP32C3) && !defined(AUTOBOB_BOARD_ESP32_DEVKIT)
#error "Select AUTOBOB_BOARD_XIAO_ESP32C3 or AUTOBOB_BOARD_ESP32_DEVKIT in config.h"
#endif

// -------------------- Wi-Fi Access Point --------------------
#define WIFI_AP_SSID "AutoBob"
// Empty password = open network (easiest on a boat). Use 8+ chars for WPA2.
#define WIFI_AP_PASSWORD ""
#define WIFI_AP_CHANNEL 6
#define WIFI_AP_MAX_CLIENTS 4

#define AUTOBOB_HOSTNAME "autobob"
#define AUTOBOB_AP_IP_A 192
#define AUTOBOB_AP_IP_B 168
#define AUTOBOB_AP_IP_C 4
#define AUTOBOB_AP_IP_D 1

#define HTTP_PORT 80
#define WS_PORT 81

// -------------------- Safety --------------------
// Phone UI repeats UP/DOWN about every 150 ms while a button is held.
// Firmware stops the motor if those keep-alives stop arriving.
static const unsigned long COMMAND_TIMEOUT_MS = 500;
static const unsigned long WS_KEEPALIVE_HINT_MS = 150;

// -------------------- Depth --------------------
// Used when no AS5600 encoder is detected (same idea as the Android prototype).
static const float FEET_PER_SECOND = 1.0f;

// Used when an AS5600 is attached. Measure your spool and update this.
static const float FEET_PER_REVOLUTION = 0.50f;
static const bool ENCODER_INVERT = false;
static const uint8_t AS5600_I2C_ADDR = 0x36;
static const unsigned long ENCODER_POLL_MS = 15;
static const unsigned long ENCODER_RETRY_MS = 2000;

// -------------------- Battery ADC --------------------
// Voltage divider ratio: Vbat = Vadc * BATTERY_DIVIDER_RATIO
// Example: two equal resistors (e.g. 200k / 200k) => 2.0
static const float BATTERY_DIVIDER_RATIO = 2.0f;
static const unsigned long BATTERY_POLL_MS = 1000;
static const int BATTERY_ADC_SAMPLES = 16;
// Readings below this are treated as "no divider attached".
static const float BATTERY_MIN_VALID_VOLTS = 0.40f;

// -------------------- Status LED --------------------
static const bool STATUS_LED_ACTIVE_HIGH = true;

// -------------------- Telemetry --------------------
static const unsigned long TELEMETRY_INTERVAL_MS = 200;
