#pragma once

#include "config.h"

// AutoBob hardware pins.
// GPIO numbers are used everywhere so the same sketch works in Arduino IDE
// after you pick the matching board.
//
// Set a pin to -1 to disable that optional function.

#if defined(AUTOBOB_BOARD_XIAO_ESP32C3)

// Seeed Studio XIAO ESP32C3 on the V16 rev 3.0a through-hole DIY carrier.
// Header labels vs GPIO:
//   D0=GPIO2  D1=GPIO3  D2=GPIO4  D3=GPIO5  D4=GPIO6  D5=GPIO7
//   D6=GPIO21 D7=GPIO20 D8=GPIO8  D9=GPIO9  D10=GPIO10
//
// Locked carrier map:
//   D0  GPIO2   I2C_SCL     AS5600. Strapping pin; SCL is pulled up at reset.
//   D1  GPIO3   VBAT_SENSE  ADC1, 100k/100k battery divider
//   D2  GPIO4   AIN1        Pololu #2130 DRV8833
//   D3  GPIO5   AIN2        Pololu #2130 DRV8833
//   D4  GPIO6   I2C_SDA     AS5600
//   D5  GPIO7   LED_R       active-LOW, common anode on VSYS
//   D6  GPIO21  spare
//   D7  GPIO20  LED_G       active-LOW
//   D8  GPIO8   nFAULT      DRV8833, active-LOW. Strapping pin; nFAULT is high when healthy.
//   D9  GPIO9   nSLEEP      DRV8833. BOOT pin; Pololu #2130 has an onboard 47k pull-up.
//   D10 GPIO10  LED_B       active-LOW
//
// ADC: use ADC1 only while Wi-Fi is on (D0/A0, D1/A1, D2/A2).
// D3/GPIO5 is ADC2 and is unreliable with Wi-Fi enabled.
// There is no user LED_BUILTIN on this board.

static const int MOTOR_IN1_PIN = 4;     // D2  -> DRV8833 AIN1
static const int MOTOR_IN2_PIN = 5;     // D3  -> DRV8833 AIN2
static const int MOTOR_NSLEEP_PIN = 9;  // D9  -> DRV8833 nSLEEP
static const int MOTOR_NFAULT_PIN = 8;  // D8  -> DRV8833 nFAULT, active-LOW

static const int LED_R_PIN = 7;         // D5  -> LED_R, active-LOW
static const int LED_G_PIN = 20;        // D7  -> LED_G, active-LOW
static const int LED_B_PIN = 10;        // D10 -> LED_B, active-LOW
static const int STATUS_LED_PIN = -1;   // D6 / GPIO21 is spare on this carrier

static const int I2C_SDA_PIN = 6;       // D4  -> AS5600 SDA
static const int I2C_SCL_PIN = 2;       // D0  -> AS5600 SCL

static const int BATTERY_ADC_PIN = 3;   // D1/A1 -> VBAT_SENSE, 100k/100k divider

static const int SPARE_PIN = 21;        // D6 spare

#elif defined(AUTOBOB_BOARD_ESP32_DEVKIT)

// Classic ESP32 DevKit / ESP-WROOM-32 pin plan carried over from the prototype docs.
static const int MOTOR_IN1_PIN = 18;
static const int MOTOR_IN2_PIN = 19;
static const int MOTOR_NSLEEP_PIN = -1;
static const int MOTOR_NFAULT_PIN = -1;

static const int LED_R_PIN = -1;
static const int LED_G_PIN = -1;
static const int LED_B_PIN = -1;
static const int STATUS_LED_PIN = 21;

static const int I2C_SDA_PIN = 32;
static const int I2C_SCL_PIN = 33;

static const int BATTERY_ADC_PIN = 34;  // input-only ADC pin on many DevKit boards

static const int SPARE_PIN = -1;

#endif

static inline bool pinEnabled(int pin) {
  return pin >= 0;
}
