import fs from "node:fs";
import path from "node:path";
import vm from "node:vm";
import { fileURLToPath } from "node:url";
import assert from "node:assert/strict";
import test from "node:test";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const html = fs.readFileSync(path.join(root, "web", "index.html"), "utf8");
const header = fs.readFileSync(path.join(root, "autobob_web", "web_ui.h"), "utf8");

function extractScript(source) {
  const match = source.match(/<script>([\s\S]*?)<\/script>/);
  assert.ok(match, "UI must include an inline script");
  return match[1];
}

test("mobile viewport and home-screen meta tags are present", () => {
  assert.match(html, /user-scalable=no/);
  assert.match(html, /viewport-fit=cover/);
  assert.match(html, /apple-mobile-web-app-capable/);
  assert.match(html, /mobile-web-app-capable/);
  assert.match(html, /touch-action:\s*manipulation/);
});

test("required controls exist", () => {
  for (const id of ["depth", "btnCalibrate", "btnUp", "btnDown", "btnStop", "btnStatus", "badge", "log", "fleetBar", "btnAllStop", "btnRename"]) {
    assert.match(html, new RegExp(`id="${id}"`));
  }
  assert.match(html, />ALL STOP</);
  assert.match(html, />Calibrate \/ Zero</);
  assert.match(html, />STOP</);
  assert.match(html, />STATUS</);
});

test("hold-to-run safety handlers are wired", () => {
  const js = extractScript(html);
  for (const token of [
    "pointerdown",
    "pointerup",
    "pointercancel",
    "lostpointercapture",
    "visibilitychange",
    "pagehide",
    "blur",
    "KEEP_ALIVE_MS = 150",
    "STOP",
    "ALL_STOP",
    "RENAME",
    "data-id",
    "selectUnit",
    "WebSocket",
    ":81/",
  ]) {
    assert.ok(js.includes(token), `missing safety/control token: ${token}`);
  }
});

test("inline UI script parses", () => {
  const js = extractScript(html);
  assert.doesNotThrow(() => new vm.Script(js, { filename: "autobob-ui.js" }));
});

test("PROGMEM header embeds the same UI", () => {
  assert.match(header, /INDEX_HTML\[\] PROGMEM/);
  assert.match(header, /user-scalable=no/);
  assert.match(header, /lostpointercapture/);
  assert.ok(header.includes("<title>AutoBob</title>"));
});

test("firmware sources keep the prototype command set and watchdog", () => {
  const commands = fs.readFileSync(path.join(root, "autobob_web", "commands.cpp"), "utf8");
  const config = fs.readFileSync(path.join(root, "autobob_web", "config.h"), "utf8");
  const pins = fs.readFileSync(path.join(root, "autobob_web", "pins.h"), "utf8");
  assert.match(commands, /"UP"/);
  assert.match(commands, /"DOWN"/);
  assert.match(commands, /"STOP"/);
  assert.match(commands, /"STATUS"/);
  assert.match(commands, /"CALIBRATE"/);
  assert.match(commands, /ALL_STOP/);
  assert.match(commands, /RENAME/);
  assert.match(config, /COMMAND_TIMEOUT_MS = 500/);
  assert.match(config, /WIFI_AP_CHANNEL 1/);
  assert.match(config, /WIFI_AP_SSID_PREFIX/);
  assert.match(pins, /AUTOBOB_BOARD_XIAO_ESP32C3/);
  assert.match(pins, /MOTOR_IN1_PIN = 4/);
  assert.match(pins, /MOTOR_IN2_PIN = 5/);
  assert.match(pins, /MOTOR_NSLEEP_PIN = 9/);
  assert.match(pins, /MOTOR_NFAULT_PIN = 8/);
  assert.match(pins, /I2C_SDA_PIN = 6/);
  assert.match(pins, /I2C_SCL_PIN = 2/);
  assert.match(pins, /LED_R_PIN = 7/);
  assert.match(pins, /LED_G_PIN = 20/);
  assert.match(pins, /LED_B_PIN = 10/);
  assert.match(pins, /BATTERY_ADC_PIN = 3/);
  assert.match(pins, /strapping/i);
});

test("firmware derives a unique SSID and speaks ESP-NOW fleet packets", () => {
  const identity = fs.readFileSync(path.join(root, "autobob_web", "identity.cpp"), "utf8");
  const fleet = fs.readFileSync(path.join(root, "autobob_web", "fleet.cpp"), "utf8");
  const sketch = fs.readFileSync(path.join(root, "autobob_web", "autobob_web.ino"), "utf8");
  assert.match(identity, /WIFI_AP_SSID_PREFIX/);
  assert.match(identity, /g_mac\[4\]/);
  assert.match(identity, /Preferences/);
  assert.match(fleet, /esp_now_init/);
  assert.match(fleet, /FF:FF:FF:FF:FF:FF|0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF/);
  assert.match(fleet, /FLEET_STALE_MS/);
  assert.match(sketch, /WIFI_AP_STA/);
  assert.match(sketch, /identitySsid/);
});
