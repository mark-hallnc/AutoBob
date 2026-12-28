import crypto from "node:crypto";
import fs from "node:fs";
import http from "node:http";
import path from "node:path";
import { fileURLToPath } from "node:url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const html = fs.readFileSync(path.join(root, "web", "index.html"));

const clients = new Set();
let unitCount = 4;
let lastTick = Date.now();

function makeUnits(count) {
  const seeds = [
    { id: "A3F1", name: "Port 1", depth: 12.4, src: "encoder" },
    { id: "B2C0", name: "Starboard 2", depth: 8.1, src: "time" },
    { id: "C91E", name: "Port 3", depth: 21.0, src: "encoder" },
    { id: "D704", name: "Starboard 4", depth: 4.6, src: "time" },
    { id: "E55A", name: "Center 5", depth: 16.2, src: "time" },
    { id: "F18B", name: "Transom 6", depth: 9.8, src: "encoder" },
  ];
  return seeds.slice(0, Math.max(1, count)).map((unit, index) => ({
    ...unit,
    motor: "STOP",
    online: true,
    stale: false,
    self: index === 0,
    age: 0,
  }));
}

let units = makeUnits(unitCount);

function selfUnit() {
  return units[0];
}

function findUnit(id) {
  if (!id) return selfUnit();
  return units.find((unit) => unit.id.toUpperCase() === id.toUpperCase()) || null;
}

function telemetry() {
  const self = selfUnit();
  return JSON.stringify({
    t: "st",
    id: self.id,
    name: self.name,
    m: self.motor,
    d: Number(self.depth.toFixed(2)),
    src: self.src,
    enc: self.src === "encoder",
    bat: null,
    ws: clients.size,
    fleet: units.map((unit) => ({
      id: unit.id,
      name: unit.name,
      d: Number(unit.depth.toFixed(2)),
      m: unit.motor,
      src: unit.src,
      online: unit.online,
      stale: unit.stale,
      self: unit.self,
      age: unit.age,
    })),
  });
}

function tickDepth() {
  const now = Date.now();
  const dt = (now - lastTick) / 1000;
  lastTick = now;
  for (const unit of units) {
    if (unit.motor === "UP") unit.depth = Math.max(0, unit.depth - dt);
    if (unit.motor === "DOWN") unit.depth += dt;
  }
}

function broadcast(msg) {
  for (const socket of clients) {
    try { socket.send(msg); } catch { /* ignore */ }
  }
}

function parseCommand(raw) {
  const text = String(raw || "").trim();
  const parts = text.split(/\s+/);
  const verb = (parts[0] || "").toUpperCase();
  return { text, verb, parts };
}

function handleCommand(socket, raw) {
  const { verb, parts } = parseCommand(raw);
  tickDepth();

  if (verb === "ALL_STOP" || verb === "ALLSTOP") {
    for (const unit of units) unit.motor = "STOP";
    socket.send("OK: ALL_STOP");
  } else if (verb === "RENAME") {
    let id = selfUnit().id;
    let nameParts = parts.slice(1);
    if (nameParts[0] && /^[0-9A-Fa-f]{4}$/.test(nameParts[0])) {
      id = nameParts[0].toUpperCase();
      nameParts = nameParts.slice(1);
    }
    const unit = findUnit(id);
    const name = nameParts.join(" ").trim();
    if (unit && name) {
      unit.name = name.slice(0, 16);
      socket.send(`OK: RENAME ${unit.name}`);
    } else {
      socket.send("RENAME failed");
    }
  } else if (verb === "STATUS") {
    const self = selfUnit();
    socket.send(`STATUS: ${self.motor} DEPTH: ${self.depth.toFixed(1)} ft SRC: ${self.src} ENC: ${self.src === "encoder" ? "YES" : "NO"} BAT: n/a WS: ${clients.size} ID: ${self.id} NAME: ${self.name} FLEET: ${units.length}`);
  } else {
    const targetId = parts[1] && /^[0-9A-Fa-f]{4}$/.test(parts[1]) ? parts[1] : null;
    const unit = findUnit(targetId);
    if (!unit) {
      socket.send("UNKNOWN UNIT");
    } else if (verb === "UP" || verb === "DOWN") {
      unit.motor = verb;
      socket.send(targetId ? `OK: ${verb} ${unit.id}` : `OK: ${verb}`);
    } else if (verb === "STOP") {
      unit.motor = "STOP";
      socket.send(targetId ? `OK: STOP ${unit.id}` : "OK: STOP");
    } else if (verb === "CALIBRATE" || verb === "CAL" || verb === "ZERO" || verb === "RESET_DEPTH") {
      unit.depth = 0;
      socket.send("CALIBRATE: ZERO");
    }
  }
  socket.send(telemetry());
}

function acceptKey(key) {
  return crypto.createHash("sha1").update(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").digest("base64");
}

function encodeFrame(text) {
  const payload = Buffer.from(text);
  if (payload.length < 126) {
    const frame = Buffer.alloc(2 + payload.length);
    frame[0] = 0x81;
    frame[1] = payload.length;
    payload.copy(frame, 2);
    return frame;
  }
  const frame = Buffer.alloc(4 + payload.length);
  frame[0] = 0x81;
  frame[1] = 126;
  frame.writeUInt16BE(payload.length, 2);
  payload.copy(frame, 4);
  return frame;
}

function decodeFrames(buffer, onText) {
  let offset = 0;
  while (offset + 2 <= buffer.length) {
    const opcode = buffer[offset] & 0x0f;
    const masked = (buffer[offset + 1] & 0x80) !== 0;
    let len = buffer[offset + 1] & 0x7f;
    let hdr = 2;
    if (len === 126) {
      if (offset + 4 > buffer.length) break;
      len = buffer.readUInt16BE(offset + 2);
      hdr = 4;
    }
    const maskLen = masked ? 4 : 0;
    if (offset + hdr + maskLen + len > buffer.length) break;
    const mask = masked ? buffer.subarray(offset + hdr, offset + hdr + 4) : null;
    const payload = Buffer.from(buffer.subarray(offset + hdr + maskLen, offset + hdr + maskLen + len));
    if (mask) {
      for (let i = 0; i < payload.length; i++) payload[i] ^= mask[i % 4];
    }
    if (opcode === 0x1) onText(payload.toString("utf8"));
    offset += hdr + maskLen + len;
  }
  return buffer.subarray(offset);
}

const pageServer = http.createServer((req, res) => {
  const url = new URL(req.url, "http://127.0.0.1");
  const requested = Number(url.searchParams.get("units") || unitCount);
  if (Number.isFinite(requested) && requested >= 1 && requested <= 6) {
    unitCount = requested;
    units = makeUnits(unitCount);
    lastTick = Date.now();
  }
  res.writeHead(200, { "Content-Type": "text/html; charset=utf-8", "Cache-Control": "no-cache" });
  res.end(html);
});

const wsServer = http.createServer();
wsServer.on("upgrade", (req, socket) => {
  const key = req.headers["sec-websocket-key"];
  socket.write(
    "HTTP/1.1 101 Switching Protocols\r\n" +
    "Upgrade: websocket\r\n" +
    "Connection: Upgrade\r\n" +
    `Sec-WebSocket-Accept: ${acceptKey(key)}\r\n\r\n`
  );

  const client = {
    send(text) { socket.write(encodeFrame(text)); },
  };
  clients.add(client);
  client.send(telemetry());

  let pending = Buffer.alloc(0);
  socket.on("data", (chunk) => {
    pending = decodeFrames(Buffer.concat([pending, chunk]), (text) => handleCommand(client, text));
  });
  const drop = () => {
    clients.delete(client);
    for (const unit of units) unit.motor = "STOP";
  };
  socket.on("close", drop);
  socket.on("error", drop);
});

setInterval(() => {
  tickDepth();
  if (clients.size) broadcast(telemetry());
}, 200);

pageServer.listen(8080, "127.0.0.1", () => {
  console.log("UI http://127.0.0.1:8080/?units=4");
});
wsServer.listen(81, "127.0.0.1", () => {
  console.log("WS ws://127.0.0.1:81");
});
