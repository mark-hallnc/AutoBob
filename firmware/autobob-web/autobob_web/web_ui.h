#pragma once

#include <Arduino.h>

// Generated from web/index.html by scripts/embed_ui.py.
// Arduino IDE users do not need to run the generator; this header is committed.

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover">
  <meta name="apple-mobile-web-app-capable" content="yes">
  <meta name="mobile-web-app-capable" content="yes">
  <meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
  <meta name="apple-mobile-web-app-title" content="AutoBob">
  <meta name="theme-color" content="#071018">
  <meta name="format-detection" content="telephone=no">
  <title>AutoBob</title>
  <style>
    :root {
      --bg: #071018;
      --panel: #101b27;
      --panel-2: #162433;
      --text: #e8eef5;
      --muted: #8aa0b5;
      --line: #243646;
      --up: #1f8a4c;
      --up-press: #176b3b;
      --down: #1d6fb8;
      --down-press: #15558c;
      --stop: #d32f2f;
      --stop-press: #9e1f1f;
      --ok: #3ddc84;
      --warn: #f5c542;
      --bad: #ff6b6b;
      --accent: #7ec8ff;
    }
    * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
    html, body {
      margin: 0;
      padding: 0;
      min-height: 100%;
      background: var(--bg);
      color: var(--text);
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
      touch-action: manipulation;
      user-select: none;
      -webkit-user-select: none;
      -webkit-touch-callout: none;
      overscroll-behavior: none;
    }
    body {
      padding: calc(12px + env(safe-area-inset-top)) 14px calc(16px + env(safe-area-inset-bottom));
    }
    .wrap { max-width: 520px; margin: 0 auto; }
    header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      margin-bottom: 10px;
    }
    h1 { margin: 0; font-size: 28px; letter-spacing: 0.02em; }
    .badge {
      border-radius: 999px;
      padding: 6px 12px;
      font-size: 13px;
      font-weight: 700;
      border: 1px solid var(--line);
      background: #1a2733;
      color: var(--muted);
    }
    .badge.connected { color: var(--ok); border-color: #1f6b45; background: #10261b; }
    .badge.reconnecting { color: var(--warn); border-color: #7a6420; background: #2a2410; }
    .badge.disconnected { color: var(--bad); border-color: #7a3030; background: #2a1414; }
    .depth-card {
      background: var(--panel);
      border: 1px solid var(--line);
      border-radius: 18px;
      padding: 16px 14px 14px;
      text-align: center;
      margin-bottom: 12px;
    }
    .depth-label { color: var(--muted); font-size: 13px; text-transform: uppercase; letter-spacing: 0.12em; }
    .depth-value { font-size: 64px; font-weight: 800; line-height: 1; margin: 6px 0 4px; }
    .depth-unit { font-size: 22px; color: var(--accent); font-weight: 700; }
    .meta { color: var(--muted); font-size: 13px; min-height: 18px; }
    button {
      appearance: none;
      border: 0;
      border-radius: 16px;
      color: white;
      font-weight: 800;
      letter-spacing: 0.04em;
      touch-action: manipulation;
    }
    button:disabled { opacity: 0.45; }
    .calibrate {
      width: 100%;
      height: 48px;
      margin-top: 12px;
      background: #2b3d4f;
      font-size: 16px;
    }
    .hold {
      width: 100%;
      height: 108px;
      font-size: 34px;
      margin: 10px 0;
      touch-action: none;
    }
    #btnUp { background: var(--up); }
    #btnUp.held { background: var(--up-press); transform: scale(0.985); }
    #btnDown { background: var(--down); }
    #btnDown.held { background: var(--down-press); transform: scale(0.985); }
    .row { display: flex; gap: 10px; margin: 8px 0 12px; }
    .row button { flex: 1; height: 64px; font-size: 22px; }
    #btnStop { background: var(--stop); }
    #btnStop:active { background: var(--stop-press); }
    #btnStatus { background: #31485c; }
    details {
      background: var(--panel);
      border: 1px solid var(--line);
      border-radius: 14px;
      padding: 8px 10px 10px;
    }
    summary {
      cursor: pointer;
      color: var(--muted);
      font-weight: 700;
      font-size: 14px;
      padding: 6px 2px;
    }
    #log {
      margin: 6px 0 0;
      height: 140px;
      overflow: auto;
      background: #0b141d;
      border-radius: 10px;
      padding: 8px;
      font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
      font-size: 12px;
      color: #c5d4e2;
      user-select: text;
      -webkit-user-select: text;
    }
    #log div { padding: 1px 0; white-space: pre-wrap; word-break: break-word; }
    .hint { color: var(--muted); font-size: 12px; text-align: center; margin-top: 10px; }
    .fleet {
      display: none;
      gap: 8px;
      padding: 2px 0 10px;
      margin-bottom: 4px;
    }
    .fleet.visible {
      display: grid;
      grid-template-columns: 1fr 1fr;
    }
    .chip {
      min-width: 0;
      background: var(--panel);
      border: 1px solid var(--line);
      border-radius: 14px;
      padding: 8px 10px;
      text-align: left;
      color: var(--text);
    }
    .chip.selected { border-color: var(--accent); background: #173049; }
    .chip.stale { opacity: 0.55; }
    .chip .name { font-size: 13px; font-weight: 800; }
    .chip .sub { font-size: 12px; color: var(--muted); margin-top: 2px; }
    .chip .dot {
      display: inline-block;
      width: 8px;
      height: 8px;
      border-radius: 50%;
      margin-right: 6px;
      background: var(--ok);
    }
    .chip.stale .dot { background: var(--warn); }
    .chip.offline .dot { background: var(--bad); }
    #btnAllStop {
      display: none;
      width: 100%;
      height: 56px;
      margin: 0 0 10px;
      background: #8e1b1b;
      font-size: 20px;
    }
    #btnAllStop.visible { display: block; }
    .rename {
      display: none;
      width: 100%;
      height: 40px;
      margin-top: 8px;
      background: #243646;
      font-size: 14px;
    }
    .rename.visible { display: block; }
  </style>
</head>
<body>
  <div class="wrap">
    <header>
      <h1>AutoBob</h1>
      <div id="badge" class="badge disconnected">Disconnected</div>
    </header>

    <div id="fleetBar" class="fleet" aria-label="AutoBob fleet"></div>
    <button id="btnAllStop" type="button" disabled>ALL STOP</button>

    <section class="depth-card">
      <div class="depth-label" id="depthLabel">Depth</div>
      <div class="depth-value"><span id="depth">0.0</span> <span class="depth-unit">ft</span></div>
      <div class="meta" id="depthMeta">Estimated depth — calibrate when bait is reeled in</div>
      <button id="btnCalibrate" class="calibrate" type="button" disabled>Calibrate / Zero</button>
      <button id="btnRename" class="rename" type="button" disabled>Rename this AutoBob</button>
    </section>

    <button id="btnUp" class="hold" type="button" disabled>UP</button>
    <button id="btnDown" class="hold" type="button" disabled>DOWN</button>

    <div class="row">
      <button id="btnStop" type="button" disabled>STOP</button>
      <button id="btnStatus" type="button" disabled>STATUS</button>
    </div>

    <details open>
      <summary>Response Log</summary>
      <div id="log"></div>
    </details>
    <div class="hint">Hold UP or DOWN to run the motor. Release, lock the screen, or leave this page to stop.</div>
  </div>

  <script>
    (function () {
      var KEEP_ALIVE_MS = 150;
      var RECONNECT_MS = 800;
      var LOG_LIMIT = 80;

      var badge = document.getElementById("badge");
      var depthEl = document.getElementById("depth");
      var depthMeta = document.getElementById("depthMeta");
      var logEl = document.getElementById("log");
      var btnUp = document.getElementById("btnUp");
      var btnDown = document.getElementById("btnDown");
      var btnStop = document.getElementById("btnStop");
      var btnStatus = document.getElementById("btnStatus");
      var btnCalibrate = document.getElementById("btnCalibrate");
      var btnRename = document.getElementById("btnRename");
      var btnAllStop = document.getElementById("btnAllStop");
      var fleetBar = document.getElementById("fleetBar");
      var depthLabel = document.getElementById("depthLabel");

      var socket = null;
      var connected = false;
      var reconnectTimer = null;
      var holdCmd = null;
      var holdTimer = null;
      var intentionalClose = false;
      var fleet = [];
      var selectedId = null;
      var selfId = null;

      function setBadge(state) {
        badge.className = "badge " + state.toLowerCase();
        badge.textContent = state;
      }

      function setControlsEnabled(on) {
        btnUp.disabled = !on;
        btnDown.disabled = !on;
        btnStop.disabled = !on;
        btnStatus.disabled = !on;
        btnCalibrate.disabled = !on;
        btnRename.disabled = !on;
        btnAllStop.disabled = !on;
      }

      function fleetMode() {
        return fleet.length > 1;
      }

      function selectedUnit() {
        for (var i = 0; i < fleet.length; i++) {
          if (fleet[i].id === selectedId) return fleet[i];
        }
        return fleet[0] || null;
      }

      function targeted(cmd) {
        if (!fleetMode() || !selectedId || selectedId === selfId) return cmd;
        return cmd + " " + selectedId;
      }

      function selectUnit(id) {
        if (holdCmd) stopHold(true);
        selectedId = id;
        renderFleet();
        applySelected();
      }

      function renderFleet() {
        var multi = fleetMode();
        fleetBar.className = multi ? "fleet visible" : "fleet";
        btnAllStop.className = multi ? "visible" : "";
        btnRename.className = multi ? "rename visible" : "rename";
        if (!multi) {
          fleetBar.innerHTML = "";
          depthLabel.textContent = "Depth";
          return;
        }

        var seen = {};
        fleet.forEach(function (unit) {
          seen[unit.id] = true;
          var chip = fleetBar.querySelector('[data-id="' + unit.id + '"]');
          if (!chip) {
            chip = document.createElement("button");
            chip.type = "button";
            chip.setAttribute("data-id", unit.id);
            chip.innerHTML = '<div class="name"><span class="dot"></span><span class="label"></span></div><div class="sub"></div>';
            chip.addEventListener("pointerdown", function (ev) {
              ev.preventDefault();
              selectUnit(chip.getAttribute("data-id"));
            });
            fleetBar.appendChild(chip);
          }
          chip.className = "chip" +
            (unit.id === selectedId ? " selected" : "") +
            (unit.stale ? " stale" : "") +
            (!unit.online && unit.stale ? " offline" : "");
          var state = unit.online ? (unit.m || "STOP") : "offline";
          chip.querySelector(".label").textContent = unit.name || unit.id;
          chip.querySelector(".sub").textContent = Number(unit.d || 0).toFixed(1) + " ft · " + state;
        });

        Array.prototype.slice.call(fleetBar.children).forEach(function (chip) {
          if (!seen[chip.getAttribute("data-id")]) fleetBar.removeChild(chip);
        });

        var current = selectedUnit();
        depthLabel.textContent = current ? (current.name || current.id) : "Depth";
      }

      function applySelected() {
        var unit = selectedUnit();
        if (!unit) return;
        if (typeof unit.d === "number") depthEl.textContent = unit.d.toFixed(1);
        var src = unit.src === "encoder" ? "AS5600 encoder" : "time estimate";
        var motor = unit.m ? (" · motor " + unit.m) : "";
        var link = unit.self ? "" : (unit.online ? " · linked" : " · stale");
        depthMeta.textContent = src + motor + link;
      }

      function addLog(msg) {
        var row = document.createElement("div");
        row.textContent = msg;
        logEl.appendChild(row);
        while (logEl.childNodes.length > LOG_LIMIT) {
          logEl.removeChild(logEl.firstChild);
        }
        logEl.scrollTop = logEl.scrollHeight;
      }

      function wsUrl() {
        var proto = location.protocol === "https:" ? "wss:" : "ws:";
        var host = location.hostname || "192.168.4.1";
        return proto + "//" + host + ":81/";
      }

      function send(cmd) {
        if (!socket || socket.readyState !== 1) return false;
        socket.send(cmd);
        if (cmd.indexOf("UP") !== 0 && cmd.indexOf("DOWN") !== 0) {
          addLog("TX: " + cmd);
        }
        return true;
      }

      function stopHold(sendStop, forceStop) {
        var wasHolding = holdCmd !== null;
        holdCmd = null;
        if (holdTimer) {
          clearInterval(holdTimer);
          holdTimer = null;
        }
        btnUp.classList.remove("held");
        btnDown.classList.remove("held");
        if (sendStop && (wasHolding || forceStop)) {
          send(targeted("STOP"));
        }
      }

      function startHold(cmd, btn) {
        if (!connected) return;
        if (holdCmd && holdCmd !== cmd) {
          stopHold(true);
        }
        holdCmd = cmd;
        btn.classList.add("held");
        send(targeted(cmd));
        addLog("TX: " + targeted(cmd) + " (hold)");
        if (holdTimer) clearInterval(holdTimer);
        holdTimer = setInterval(function () {
          if (holdCmd) send(targeted(holdCmd));
        }, KEEP_ALIVE_MS);
      }

      function bindHold(btn, cmd) {
        btn.addEventListener("pointerdown", function (ev) {
          ev.preventDefault();
          try { btn.setPointerCapture(ev.pointerId); } catch (e) {}
          startHold(cmd, btn);
        });
        btn.addEventListener("pointerup", function (ev) {
          ev.preventDefault();
          stopHold(true);
        });
        btn.addEventListener("pointercancel", function () {
          stopHold(true);
        });
        btn.addEventListener("lostpointercapture", function () {
          stopHold(true);
        });
        btn.addEventListener("contextmenu", function (ev) {
          ev.preventDefault();
        });
      }

      function applyTelemetry(data) {
        if (data.id) selfId = data.id;
        if (Array.isArray(data.fleet) && data.fleet.length) {
          fleet = data.fleet;
          if (!selectedId || !fleet.some(function (unit) { return unit.id === selectedId; })) {
            selectedId = selfId || fleet[0].id;
          }
          renderFleet();
          applySelected();
          if (typeof data.bat === "number" && selectedId === selfId) {
            depthMeta.textContent += " · " + data.bat.toFixed(2) + " V";
          }
          return;
        }
        if (typeof data.d === "number") {
          depthEl.textContent = data.d.toFixed(1);
        }
        var src = data.src === "encoder" ? "AS5600 encoder" : "time estimate";
        var bat = (typeof data.bat === "number") ? (" · " + data.bat.toFixed(2) + " V") : "";
        var motor = data.m ? (" · motor " + data.m) : "";
        depthMeta.textContent = src + motor + bat;
      }

      function handleMessage(raw) {
        var text = String(raw || "").trim();
        if (!text) return;
        if (text.charAt(0) === "{") {
          try {
            var data = JSON.parse(text);
            if (data.t === "st") {
              applyTelemetry(data);
              return;
            }
            if (data.t === "log" && data.msg) {
              addLog("RX: " + data.msg);
              return;
            }
          } catch (e) {}
        }
        if (text.indexOf("OK: UP") !== 0 && text.indexOf("OK: DOWN") !== 0) {
          addLog("RX: " + text);
        }
        if (text.indexOf("CALIBRATE: ZERO") !== -1 && (!selectedId || selectedId === selfId)) {
          depthEl.textContent = "0.0";
        }
      }

      function scheduleReconnect() {
        if (reconnectTimer) return;
        setBadge("Reconnecting");
        reconnectTimer = setTimeout(function () {
          reconnectTimer = null;
          connect();
        }, RECONNECT_MS);
      }

      function connect() {
        if (socket && (socket.readyState === 0 || socket.readyState === 1)) return;
        setBadge(connected ? "Reconnecting" : "Disconnected");
        try {
          socket = new WebSocket(wsUrl());
        } catch (e) {
          addLog("WebSocket error: " + e.message);
          scheduleReconnect();
          return;
        }

        socket.onopen = function () {
          connected = true;
          intentionalClose = false;
          setBadge("Connected");
          setControlsEnabled(true);
          addLog("Connected to AutoBob");
          send("STATUS");
        };

        socket.onmessage = function (ev) {
          handleMessage(ev.data);
        };

        socket.onerror = function () {
          addLog("Connection error");
        };

        socket.onclose = function () {
          var wasConnected = connected;
          connected = false;
          stopHold(false);
          setControlsEnabled(false);
          setBadge("Disconnected");
          if (wasConnected) addLog("Disconnected");
          if (!intentionalClose) scheduleReconnect();
        };
      }

      bindHold(btnUp, "UP");
      bindHold(btnDown, "DOWN");

      btnStop.addEventListener("click", function () {
        stopHold(false);
        send(targeted("STOP"));
      });
      btnAllStop.addEventListener("click", function () {
        stopHold(false);
        send("ALL_STOP");
      });
      btnStatus.addEventListener("click", function () {
        send("STATUS");
      });
      btnCalibrate.addEventListener("click", function () {
        send(targeted("CALIBRATE"));
      });
      btnRename.addEventListener("click", function () {
        var current = selectedUnit();
        var next = window.prompt("Name this AutoBob", current ? (current.name || "") : "");
        if (!next) return;
        if (selectedId && selectedId !== selfId) send("RENAME " + selectedId + " " + next);
        else send("RENAME " + next);
      });

      function haltForSafety(reason) {
        if (holdCmd || connected) {
          addLog("Safety stop: " + reason);
        }
        stopHold(true, true);
      }

      window.addEventListener("blur", function () { haltForSafety("window blur"); });
      window.addEventListener("pagehide", function () { haltForSafety("page hide"); });
      document.addEventListener("visibilitychange", function () {
        if (document.hidden) haltForSafety("screen hidden");
      });
      window.addEventListener("beforeunload", function () {
        stopHold(true);
      });

      setControlsEnabled(false);
      setBadge("Disconnected");
      connect();
    })();
  </script>
</body>
</html>

)HTML";
