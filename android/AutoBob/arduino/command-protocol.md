# AutoBob ESP32 Bluetooth Protocol

The Android app talks to the ESP32 over Bluetooth Classic Serial.

Device name:
AutoBob-ESP32

Commands:
- UP
- DOWN
- STOP
- STATUS

Behavior:
- UP runs the motor upward.
- DOWN runs the motor downward.
- STOP stops the motor.
- Android app should send UP or DOWN repeatedly every 150–200 ms while button is held.
- ESP32 stops motor automatically if no command is received within 500 ms.

Current pin plan:
- GPIO18 -> DRV8833 IN1
- GPIO19 -> DRV8833 IN2
- GPIO21 -> Green UP LED
- GPIO22 -> Red DOWN LED
- GPIO32 -> INA219 SDA
- GPIO33 -> INA219 SCL