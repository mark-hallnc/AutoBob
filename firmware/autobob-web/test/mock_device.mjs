import crypto from "node:crypto";
import fs from "node:fs";
import http from "node:http";
import path from "node:path";
import { fileURLToPath } from "node:url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const html = fs.readFileSync(path.join(root, "web", "index.html"));

let motor = "STOP";
let depth = 0;
let lastTick = Date.now();
const clients = new Set();

function telemetry() {
  return JSON.stringify({
    t: "st",
    m: motor,
    d: Number(depth.toFixed(2)),
    src: "time",
    enc: false,
    bat: null,
    ws: clients.size,
  });
}

function tickDepth() {
  const now = Date.now();
  const dt = (now - lastTick) / 1000;
  lastTick = now;
  if (motor === "UP") depth = Math.max(0, depth - dt);
  if (motor === "DOWN") depth += dt;
}

function broadcast(msg) {
  for (const socket of clients) {
    try { socket.send(msg); } catch { /* ignore */ }
  }
}

function handleCommand(socket, raw) {
  const cmd = String(raw || "").trim().toUpperCase();
  tickDepth();
  if (cmd === "UP" || cmd === "DOWN") {
    motor = cmd;
    socket.send(`OK: ${cmd}`);
  } else if (cmd === "STOP") {
    motor = "STOP";
    socket.send("OK: STOP");
  } else if (cmd === "STATUS") {
    socket.send(`STATUS: ${motor} DEPTH: ${depth.toFixed(1)} ft SRC: time ENC: NO BAT: n/a WS: ${clients.size}`);
  } else if (cmd === "CALIBRATE" || cmd === "ZERO" || cmd === "RESET_DEPTH") {
    depth = 0;
    socket.send("CALIBRATE: ZERO");
  }
  socket.send(telemetry());
}

function acceptKey(key) {
  return crypto.createHash("sha1").update(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").digest("base64");
}

function encodeFrame(text) {
  const payload = Buffer.from(text);
  const frame = Buffer.alloc(2 + payload.length);
  frame[0] = 0x81;
  frame[1] = payload.length;
  payload.copy(frame, 2);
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
    motor = "STOP";
  };
  socket.on("close", drop);
  socket.on("error", drop);
});

setInterval(() => {
  tickDepth();
  if (clients.size) broadcast(telemetry());
}, 200);

pageServer.listen(8080, "127.0.0.1", () => {
  console.log("UI http://127.0.0.1:8080");
});
wsServer.listen(81, "127.0.0.1", () => {
  console.log("WS ws://127.0.0.1:81");
});
