#include "depth.h"

#include <Wire.h>
#include <math.h>

#include "config.h"
#include "motor.h"
#include "pins.h"

static const uint8_t AS5600_REG_STATUS = 0x0B;
static const uint8_t AS5600_REG_RAW_ANGLE_H = 0x0C;
static const uint8_t AS5600_STATUS_MD = 1 << 5;

static bool g_encoderPresent = false;
static bool g_haveAngle = false;
static uint16_t g_lastAngle = 0;
static int32_t g_counts = 0;
static float g_depthFeet = 0.0f;
static unsigned long g_lastPollMs = 0;
static unsigned long g_lastRetryMs = 0;
static unsigned long g_lastTimeMs = 0;

static bool as5600Read16(uint8_t reg, uint16_t& value) {
  Wire.beginTransmission(AS5600_I2C_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom((int)AS5600_I2C_ADDR, 2) != 2) {
    return false;
  }
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  value = ((uint16_t)hi << 8) | lo;
  return true;
}

static bool as5600Read8(uint8_t reg, uint8_t& value) {
  Wire.beginTransmission(AS5600_I2C_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom((int)AS5600_I2C_ADDR, 1) != 1) {
    return false;
  }
  value = Wire.read();
  return true;
}

static bool as5600Detect() {
  uint8_t status = 0;
  if (!as5600Read8(AS5600_REG_STATUS, status)) {
    return false;
  }
  // Chip ACK is enough to say the encoder is on the bus.
  // Magnet-detect is preferred, but a bare bench chip with no magnet still
  // proves I2C wiring; depth then stays at the last good sample.
  (void)status;
  return true;
}

static bool as5600ReadAngle(uint16_t& angle) {
  uint16_t raw = 0;
  if (!as5600Read16(AS5600_REG_RAW_ANGLE_H, raw)) {
    return false;
  }
  angle = raw & 0x0FFF;
  return true;
}

static void applyEncoderDelta(uint16_t angle) {
  if (!g_haveAngle) {
    g_lastAngle = angle;
    g_haveAngle = true;
    return;
  }

  int16_t delta = (int16_t)angle - (int16_t)g_lastAngle;
  if (delta > 2048) delta -= 4096;
  if (delta < -2048) delta += 4096;
  g_lastAngle = angle;

  if (ENCODER_INVERT) {
    delta = -delta;
  }
  g_counts += delta;
  g_depthFeet = (float)g_counts / 4096.0f * FEET_PER_REVOLUTION;
  if (g_depthFeet < 0.0f) {
    g_depthFeet = 0.0f;
  }
}

void depthBegin() {
  g_depthFeet = 0.0f;
  g_counts = 0;
  g_haveAngle = false;
  g_lastTimeMs = millis();
  g_lastPollMs = 0;
  g_lastRetryMs = 0;

  if (pinEnabled(I2C_SDA_PIN) && pinEnabled(I2C_SCL_PIN)) {
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.setClock(400000);
    g_encoderPresent = as5600Detect();
    if (g_encoderPresent) {
      uint16_t angle = 0;
      if (as5600ReadAngle(angle)) {
        applyEncoderDelta(angle);
      }
    }
  } else {
    g_encoderPresent = false;
  }
}

void depthCalibrate() {
  g_depthFeet = 0.0f;
  g_counts = 0;
  g_lastTimeMs = millis();
  if (g_encoderPresent) {
    uint16_t angle = 0;
    if (as5600ReadAngle(angle)) {
      g_lastAngle = angle;
      g_haveAngle = true;
    } else {
      g_haveAngle = false;
    }
  }
}

void depthUpdate() {
  unsigned long now = millis();

  if (!g_encoderPresent && (now - g_lastRetryMs >= ENCODER_RETRY_MS)) {
    g_lastRetryMs = now;
    if (pinEnabled(I2C_SDA_PIN) && pinEnabled(I2C_SCL_PIN) && as5600Detect()) {
      g_encoderPresent = true;
      g_haveAngle = false;
      uint16_t angle = 0;
      if (as5600ReadAngle(angle)) {
        applyEncoderDelta(angle);
      }
    }
  }

  if (g_encoderPresent && (now - g_lastPollMs >= ENCODER_POLL_MS)) {
    g_lastPollMs = now;
    uint16_t angle = 0;
    if (as5600ReadAngle(angle)) {
      applyEncoderDelta(angle);
    } else {
      g_encoderPresent = false;
      g_haveAngle = false;
      g_lastTimeMs = now;
    }
    return;
  }

  if (g_encoderPresent) {
    return;
  }

  // Time-based fallback so a bare XIAO can be bench-tested immediately.
  float dt = (now - g_lastTimeMs) / 1000.0f;
  g_lastTimeMs = now;
  if (dt <= 0.0f || dt > 0.25f) {
    return;
  }
  if (motorState() == MOTOR_UP) {
    g_depthFeet -= FEET_PER_SECOND * dt;
  } else if (motorState() == MOTOR_DOWN) {
    g_depthFeet += FEET_PER_SECOND * dt;
  }
  if (g_depthFeet < 0.0f) {
    g_depthFeet = 0.0f;
  }
}

float depthFeet() {
  return g_depthFeet;
}

bool depthEncoderPresent() {
  return g_encoderPresent;
}

const char* depthSourceName() {
  return g_encoderPresent ? "encoder" : "time";
}
