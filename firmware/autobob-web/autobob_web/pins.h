#pragma once

#include "config.h"

// AutoBob hardware pins.
// GPIO numbers are used everywhere so the same sketch works in Arduino IDE
// after you pick the matching board.
//
// Set a pin to -1 to disable that optional function.
//
// After the V16 carrier PCB pinout is locked, edit only this file.

#if defined(AUTOBOB_BOARD_XIAO_ESP32C3)

// Seeed Studio XIAO ESP32C3
// Header labels vs GPIO:
//   D0=GPIO2  D1=GPIO3  D2=GPIO4  D3=GPIO5  D4=GPIO6  D5=GPIO7
//   D6=GPIO21 D7=GPIO20 D8=GPIO8  D9=GPIO9  D10=GPIO10
//
// Strapping / boot pins — do not use for motor, encoder, or LED:
//   D0 / GPIO2  strapping (must not be pulled LOW at reset)
//   D8 / GPIO8  strapping (must be HIGH for download boot)
//   D9 / GPIO9  BOOT button
//
// ADC: use ADC1 only while Wi-Fi is on (D0/A0, D1/A1, D2/A2).
// D3/GPIO5 is ADC2 and is unreliable with Wi-Fi enabled.
// There is no user LED_BUILTIN on this board; wire an external LED to STATUS_LED_PIN.

static const int MOTOR_IN1_PIN = 4;     // D2  -> DRV8833 IN1
static const int MOTOR_IN2_PIN = 5;     // D3  -> DRV8833 IN2
static const int MOTOR_NSLEEP_PIN = 10; // D10 -> DRV8833 nSLEEP (optional, -1 if the module pull-up is left in place)

static const int STATUS_LED_PIN = 21;   // D6  -> status LED + ~150 ohm resistor to GND

static const int I2C_SDA_PIN = 6;       // D4  -> AS5600 SDA
static const int I2C_SCL_PIN = 7;       // D5  -> AS5600 SCL

// D1/A1 is ADC1 and is not a strapping pin. Seeed's battery example uses A0/D0,
// but D0 is GPIO2 (strapping). Prefer D1 unless your carrier PCB says otherwise.
static const int BATTERY_ADC_PIN = 3;   // D1/A1 -> battery divider midpoint (optional)

#elif defined(AUTOBOB_BOARD_ESP32_DEVKIT)

// Classic ESP32 DevKit / ESP-WROOM-32 pin plan carried over from the prototype docs.
static const int MOTOR_IN1_PIN = 18;
static const int MOTOR_IN2_PIN = 19;
static const int MOTOR_NSLEEP_PIN = -1;

static const int STATUS_LED_PIN = 21;

static const int I2C_SDA_PIN = 32;
static const int I2C_SCL_PIN = 33;

static const int BATTERY_ADC_PIN = 34;  // input-only ADC pin on many DevKit boards

#endif

static inline bool pinEnabled(int pin) {
  return pin >= 0;
}
