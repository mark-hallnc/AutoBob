# AutoBob Wi-Fi Web UI (XIAO ESP32C3)

Self-contained firmware that turns a **Seeed Studio XIAO ESP32C3** into an offline boat controller for AutoBob.

The ESP32 hosts its own Wi-Fi access point and a mobile-first web page. iPhone and Android users open the page in Safari or Chrome. No app-store install is required, and the system works with no internet.

Every unit runs the **same sketch**. One powered AutoBob behaves as a standalone controller. Two or more units discover each other over ESP-NOW with no extra radio hardware.

The older Bluetooth Classic prototype remains in `android/` and `arduino/` for reference. This firmware lives only in `firmware/autobob-web/`.

## What you get

- Unique per-unit Wi-Fi AP name, for example `AutoBob-A3F1`
- Captive portal that redirects phones to `http://192.168.4.1`
- Unique mDNS name, for example `http://autobob-a3f1.local`
- Dark, hold-to-run web UI with depth, calibrate, UP, DOWN, STOP, STATUS, rename, and a response log
- Fleet bar and **ALL STOP** when two or more AutoBobs are online
- WebSocket motor control on port 81
- ESP-NOW fleet beacons and command relay on a fixed Wi-Fi channel
- 150 ms keep-alives while a button is held
- Immediate `STOP` on release, finger slip, screen lock, page hide, or WebSocket disconnect
- 500 ms firmware watchdog on every unit if keep-alives stop
- USB Serial Monitor commands: `UP`, `DOWN`, `STOP`, `STATUS`, `CALIBRATE`, `RENAME`, `ALL_STOP`
- DRV8833 motor outputs, optional `nSLEEP`, status LED, optional AS5600 depth encoder, optional battery ADC
- Time-based depth fallback (`FEET_PER_SECOND`) when no AS5600 is attached, so a bare XIAO can be bench-tested

## Folder layout

```
firmware/autobob-web/
  README.md
  platformio.ini
  web/index.html              # editable UI source
  scripts/embed_ui.py         # regenerates the PROGMEM header
  autobob_web/
    autobob_web.ino           # Arduino IDE entry point
    config.h                  # Wi-Fi, channel, timeouts, depth, fleet
    pins.h                    # all hardware pins
    identity.cpp              # MAC-based SSID and persisted name
    fleet.cpp                 # ESP-NOW discovery and command relay
    web_ui.h                  # UI embedded in flash (already generated)
    ...
```

Arduino IDE users only need `autobob_web/autobob_web.ino`. The HTML/CSS/JS is already compiled into `web_ui.h`, so a single Upload is enough. No LittleFS upload step is required.

## Hardware hookup (XIAO ESP32C3 + V16 rev 3.0a carrier)

These defaults match the approved V16 rev 3.0a bare through-hole DIY carrier for the Seeed Studio XIAO ESP32C3. The classic ESP32 DevKit pin map in `pins.h` is unchanged for bench testing.

| XIAO pin | GPIO | Carrier net | Notes |
| --- | --- | --- | --- |
| D0 | GPIO2 | `I2C_SCL` | AS5600 clock. Strapping pin; the I2C pull-up keeps it HIGH at reset |
| D1 / A1 | GPIO3 | `VBAT_SENSE` | ADC1 battery sense, 100k/100k divider |
| D2 | GPIO4 | `AIN1` | Pololu #2130 DRV8833 |
| D3 | GPIO5 | `AIN2` | Pololu #2130 DRV8833 |
| D4 | GPIO6 | `I2C_SDA` | AS5600 data |
| D5 | GPIO7 | `LED_R` | Active-LOW, common anode on VSYS |
| D6 | GPIO21 | spare | Unused |
| D7 | GPIO20 | `LED_G` | Active-LOW |
| D8 | GPIO8 | `nFAULT` | DRV8833 fault, active-LOW. Strapping pin; healthy `nFAULT` is HIGH |
| D9 | GPIO9 | `nSLEEP` | DRV8833 sleep. BOOT pin; Pololu #2130 has an onboard 47k pull-up |
| D10 | GPIO10 | `LED_B` | Active-LOW |

LED behavior on the carrier:

- Idle: blue heartbeat
- UP: green
- DOWN: blue
- `nFAULT` asserted: red, and the motor is stopped

**D3 / GPIO5** is ADC2. It is fine as a digital motor pin, but do not use it for battery ADC while Wi-Fi is on.

Power the DRV8833 motor supply from the motor battery / buck converter, not from the XIAO 3V3 pin. Share GND between the XIAO, driver, and supply.

### Bare-board bench test

A stock XIAO ESP32C3 with only USB power is enough to:

1. Flash the firmware
2. Join that unit's unique `AutoBob-XXXX` Wi-Fi network
3. Open the web UI
4. Watch Serial Monitor at 115200 baud

The motor pins will toggle even if no DRV8833 is attached. Depth uses the time estimate until an AS5600 answers on I2C.

### AS5600 depth

If the encoder is detected, depth is counted from magnet angle and `FEET_PER_REVOLUTION` in `config.h`. Measure your spool and update that constant. If the encoder is missing or unplugged, firmware falls back to `FEET_PER_SECOND`.

`CALIBRATE` / `ZERO` sets the current position to 0.0 ft.

### Battery voltage

The V16 carrier feeds `VBAT_SENSE` from a 100k/100k divider into **D1/A1**. Firmware uses `BATTERY_DIVIDER_RATIO = 2.0`. If no divider is attached, STATUS reports `BAT: n/a`.

## Arduino IDE flash steps

1. Install [Arduino IDE](https://www.arduino.cc/en/software).
2. Open **File → Preferences** and add this Boards Manager URL:  
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Open **Tools → Board → Boards Manager**, search for `esp32`, and install **esp32 by Espressif**.
4. Open `firmware/autobob-web/autobob_web/autobob_web.ino`.
5. Select **Tools → Board → ESP32 Arduino → XIAO_ESP32C3**.
6. Select the USB port. On many machines the XIAO enumerates as a USB CDC serial device.
7. Click **Upload**. If upload does not start, hold **BOOT**, tap **RESET**, release **BOOT**, then upload again.
8. Open Serial Monitor at **115200** baud. You should see the unique AP name, unit ID, and `AutoBob ready`.

No extra Arduino libraries are required. Wi-Fi, WebServer, DNSServer, ESPmDNS, Preferences, ESP-NOW, and Wire all ship with the ESP32 board package.

Flash the same sketch onto every AutoBob. Do not change the sketch per unit.

## PlatformIO flash steps

```bash
cd firmware/autobob-web
pio run -e seeed_xiao_esp32c3 -t upload
pio device monitor -b 115200
```

A classic ESP32 DevKit build is also available:

```bash
pio run -e esp32dev -t upload
```

That environment defines `AUTOBOB_FORCE_DEVKIT` and uses the prototype DevKit pin map in `pins.h`.

## Unique Wi-Fi names

Each unit builds its default SSID from the last 4 hex digits of its MAC address:

- Unit A → `AutoBob-A3F1`
- Unit B → `AutoBob-B2C0`

That keeps nearby boats and a multi-bob spread from advertising the same network name. The matching mDNS host is `autobob-a3f1.local`.

To force one shared SSID, set `WIFI_AP_SSID_OVERRIDE` in `config.h`. Leave it empty for the unique default.

The default firmware leaves the AP open so a boat phone can join quickly. To require a password, set `WIFI_AP_PASSWORD` to 8 or more characters and reflash every unit with the same password.

## Connect from iPhone or Android

1. Power the XIAO from USB, a 3.7 V cell on the BAT pads, or the boat 5 V rail.
2. On the phone, join that unit's Wi-Fi network, for example **AutoBob-A3F1**. Serial Monitor prints the exact name at boot.
3. Many phones open the AutoBob page automatically through the captive portal. If they do not, open Safari or Chrome and go to:
   - `http://192.168.4.1`
   - or the unit's mDNS name, such as `http://autobob-a3f1.local`
4. Optional: use **Add to Home Screen** so AutoBob opens like a full-screen web app.
5. Wait for the badge to show **Connected**.
6. Hold **UP** or **DOWN** to run the motor. Release to stop. Use the red **STOP** button at any time.

The phone will usually warn that the AutoBob network has no internet. Stay connected to that AutoBob AP anyway. Cellular data can remain on, but the control page itself is served only by the ESP32.

Every AutoBob uses the same local address `192.168.4.1` on its own AP. The phone talks only to the unit it joined. That joined unit becomes the session hub for the rest of the fleet.

### iPhone notes

- If iOS opens a captive-portal sheet, use that page, then optionally Add to Home Screen.
- If the sheet disappears, open Safari and type `http://192.168.4.1`.
- Keep the AutoBob tab in the foreground while jogging the motor. Locking the phone or switching apps sends `STOP`.

### Android notes

- If Chrome says the network has no internet, tap the notification and choose to stay connected.
- Then open `http://192.168.4.1`.

## One AutoBob, standalone

If only one unit is powered on, the UI stays a single-bob controller:

- No fleet bar
- No ALL STOP button
- UP / DOWN / STOP / Calibrate act on the local motor, same as before

ESP-NOW still runs in the background. The extra fleet controls appear only after a second unit is heard.

## Two to six or more AutoBobs

1. Flash the same firmware onto every unit.
2. Power them on. Each starts its own unique AP and broadcasts ESP-NOW telemetry about every 400 ms on `WIFI_AP_CHANNEL` (default channel 1).
3. Join **any one** unit's Wi-Fi from the phone.
4. The page on that hub shows a compact fleet bar with each bob's name, live depth, motor state, and online/stale status.
5. Tap a chip to target that bob. Hold UP/DOWN, Calibrate, STOP, and Rename then apply to the selected unit.
6. **ALL STOP** immediately halts every bob.

Default names are `AutoBob-XXXX`. Use **Rename this AutoBob** to store a boat name such as `Port 1` or `Starboard 2`. The name is saved in NVS and survives reboot.

A peer is marked stale if its beacon is missing for about 2.5 seconds, and forgotten after about 15 seconds.

### Failover

The phone is the only operator console. The unit whose AP you joined is only a relay.

If that hub battery dies:

1. Join any other AutoBob's unique Wi-Fi network.
2. Open `http://192.168.4.1` again.
3. That unit becomes the new hub and shows the remaining fleet.

No pairing step is required.

### Fleet radio settings

SoftAP, WebSockets, and ESP-NOW share one fixed 2.4 GHz channel. Change `WIFI_AP_CHANNEL` in `config.h` only if you must, and use the same channel on every unit. The firmware starts `WIFI_AP_STA` so the AP and ESP-NOW can coexist on both the XIAO ESP32C3 and a classic ESP32.

## Using the web UI

- **Depth** is shown in feet. The subtitle reports encoder vs time estimate, motor state, and battery voltage when available.
- **Calibrate / Zero** zeros depth on the selected ESP32.
- **Rename this AutoBob** stores a short name on the selected unit.
- **UP** and **DOWN** are hold-to-run. The page repeats the command every 150 ms while the button is held.
- Releasing the button, sliding off it, cancelling the pointer, losing capture, switching apps, or locking the screen sends `STOP`.
- **STOP** halts the selected motor.
- **ALL STOP** appears when two or more units are online and halts every bob.
- **STATUS** asks the hub for motor, depth, encoder, battery, identity, and fleet count.
- The connection badge shows Connected, Reconnecting, or Disconnected.
- The response log is collapsible on a phone.

## Safety behavior

| Event | Result |
| --- | --- |
| Finger released from UP/DOWN | UI sends `STOP` immediately |
| Pointer cancel / lost capture / window blur / screen lock | UI sends `STOP` |
| Phone leaves Wi-Fi or WebSocket drops | Hub stops locally and broadcasts `ALL_STOP` |
| Keep-alives stop while a phone or ESP-NOW move is active | That unit stops its own motor after 500 ms |
| Hub goes out of range or loses power | Remote units stop themselves when hold heartbeats cease |
| USB Serial `UP` / `DOWN` | Motor latches until `STOP` so bench tests are practical |

The Serial latch is only for USB debugging. Phone and fleet control always use keep-alives plus the local watchdog on every peer.

## USB Serial commands

Open Serial Monitor at 115200 and send a command followed by Enter:

- `UP`
- `DOWN`
- `STOP`
- `STATUS`
- `CALIBRATE` (also `ZERO`, `CAL`, or `RESET_DEPTH`)
- `RENAME Port 1`
- `ALL_STOP`
- `FLEET`
- `HELP`

## Changing boards or pins

1. Open `autobob_web/pins.h`.
2. Keep `AUTOBOB_BOARD_XIAO_ESP32C3` for the Seeed board, or switch `config.h` to `AUTOBOB_BOARD_ESP32_DEVKIT`.
3. Change only the pin constants. Use `-1` to disable an optional pin.
4. Reflash.

## Regenerating the embedded UI

If you edit `web/index.html`, refresh the PROGMEM header before flashing:

```bash
python3 firmware/autobob-web/scripts/embed_ui.py
```

Then upload again. The committed `web_ui.h` is what Arduino IDE compiles.

## Local checks used while developing this firmware

```bash
python3 firmware/autobob-web/scripts/embed_ui.py
node --test firmware/autobob-web/test/ui_assets.test.mjs
arduino-cli compile --fqbn esp32:esp32:XIAO_ESP32C3 firmware/autobob-web/autobob_web
arduino-cli compile --fqbn esp32:esp32:esp32 --build-property compiler.cpp.extra_flags=-DAUTOBOB_FORCE_DEVKIT=1 firmware/autobob-web/autobob_web
```

A local mock of a 4-bob fleet is available for UI work:

```bash
sudo /exec-daemon/node firmware/autobob-web/test/mock_device.mjs
# then open http://127.0.0.1:8080/?units=4
```
