#pragma once

#include <Arduino.h>
#include <string.h>

// Compact SHA-1 + Base64 used only for the WebSocket handshake.
// Avoids depending on a particular mbedtls API across ESP32 Arduino cores.

namespace autobob_crypto {

inline uint32_t rol32(uint32_t value, uint8_t bits) {
  return (value << bits) | (value >> (32 - bits));
}

inline void sha1(const uint8_t* data, size_t len, uint8_t out[20]) {
  uint32_t h0 = 0x67452301;
  uint32_t h1 = 0xEFCDAB89;
  uint32_t h2 = 0x98BADCFE;
  uint32_t h3 = 0x10325476;
  uint32_t h4 = 0xC3D2E1F0;

  uint64_t bitLen = (uint64_t)len * 8ULL;
  size_t paddedLen = ((len + 8) / 64 + 1) * 64;
  uint8_t block[64];

  for (size_t offset = 0; offset < paddedLen; offset += 64) {
    memset(block, 0, sizeof(block));
    for (size_t i = 0; i < 64; i++) {
      size_t idx = offset + i;
      if (idx < len) {
        block[i] = data[idx];
      } else if (idx == len) {
        block[i] = 0x80;
      }
    }
    if (offset + 64 == paddedLen) {
      for (int i = 0; i < 8; i++) {
        block[63 - i] = (uint8_t)(bitLen >> (8 * i));
      }
    }

    uint32_t w[80];
    for (int i = 0; i < 16; i++) {
      w[i] = ((uint32_t)block[i * 4] << 24) |
             ((uint32_t)block[i * 4 + 1] << 16) |
             ((uint32_t)block[i * 4 + 2] << 8) |
             ((uint32_t)block[i * 4 + 3]);
    }
    for (int i = 16; i < 80; i++) {
      w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }

    uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
    for (int i = 0; i < 80; i++) {
      uint32_t f, k;
      if (i < 20) {
        f = (b & c) | ((~b) & d);
        k = 0x5A827999;
      } else if (i < 40) {
        f = b ^ c ^ d;
        k = 0x6ED9EBA1;
      } else if (i < 60) {
        f = (b & c) | (b & d) | (c & d);
        k = 0x8F1BBCDC;
      } else {
        f = b ^ c ^ d;
        k = 0xCA62C1D6;
      }
      uint32_t temp = rol32(a, 5) + f + e + k + w[i];
      e = d;
      d = c;
      c = rol32(b, 30);
      b = a;
      a = temp;
    }
    h0 += a;
    h1 += b;
    h2 += c;
    h3 += d;
    h4 += e;
  }

  uint32_t hs[5] = {h0, h1, h2, h3, h4};
  for (int i = 0; i < 5; i++) {
    out[i * 4] = (uint8_t)(hs[i] >> 24);
    out[i * 4 + 1] = (uint8_t)(hs[i] >> 16);
    out[i * 4 + 2] = (uint8_t)(hs[i] >> 8);
    out[i * 4 + 3] = (uint8_t)hs[i];
  }
}

inline void base64Encode(const uint8_t* data, size_t len, char* out, size_t outSize) {
  static const char* tbl = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t o = 0;
  for (size_t i = 0; i < len; i += 3) {
    uint32_t n = ((uint32_t)data[i]) << 16;
    if (i + 1 < len) n |= ((uint32_t)data[i + 1]) << 8;
    if (i + 2 < len) n |= data[i + 2];
    if (o + 4 >= outSize) break;
    out[o++] = tbl[(n >> 18) & 63];
    out[o++] = tbl[(n >> 12) & 63];
    out[o++] = (i + 1 < len) ? tbl[(n >> 6) & 63] : '=';
    out[o++] = (i + 2 < len) ? tbl[n & 63] : '=';
  }
  if (o < outSize) out[o] = '\0';
}

inline void websocketAccept(const char* clientKey, char* out, size_t outSize) {
  char combined[128];
  snprintf(combined, sizeof(combined), "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", clientKey);
  uint8_t digest[20];
  sha1(reinterpret_cast<const uint8_t*>(combined), strlen(combined), digest);
  base64Encode(digest, 20, out, outSize);
}

}  // namespace autobob_crypto
