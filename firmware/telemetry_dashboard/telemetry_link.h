// Reads telemetry messages from the STM32. No ESP32 code, so it can be tested on a PC.
//
// Format: $1,demo,link,steering,throttle,lq,rssi*CC\n
//   1         format version
//   demo      1 = made-up data, 0 = real data
//   link      1 = remote connected, 0 = signal lost
//   steering, throttle   microseconds, 800 to 2200
//   lq        signal quality, 0 to 100 percent
//   rssi      signal strength, -140 to 0 dBm
//   CC        CRC-8 (polynomial 0xD5) of everything between $ and *,
//             as two uppercase hex digits
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "telemetry.h"

class TelemetryDecoder {
 public:
  uint32_t rejected = 0;

  void reset() {
    len_ = 0;
    active_ = false;
  }

  // Returns true when a complete, valid message has updated "out". A bad message
  // never changes it, not even its time, so it cannot look like new data.
  bool push(char c, uint32_t nowMs, Telemetry &out) {
    if (c == '$') {  // always the start of a new message
      if (active_) rejected++;
      len_ = 0;
      active_ = true;
      return false;
    }
    if (!active_) return false;
    if (c != '\n') {
      if (len_ < sizeof buf_) {
        buf_[len_++] = c;
      } else {
        rejected++;
        reset();
      }
      return false;
    }
    const bool ok = parse(nowMs, out);
    if (!ok) rejected++;
    reset();
    return ok;
  }

 private:
  char buf_[48];
  size_t len_ = 0;
  bool active_ = false;

  static uint8_t crc8(const char *p, size_t n) {
    uint8_t crc = 0;
    while (n--) {
      crc ^= static_cast<uint8_t>(*p++);
      for (int i = 0; i < 8; i++) {
        crc = static_cast<uint8_t>((crc << 1) ^ ((crc & 0x80) ? 0xD5 : 0));
      }
    }
    return crc;
  }

  static int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  }

  bool parse(uint32_t nowMs, Telemetry &out) const {
    if (len_ < 4 || buf_[len_ - 3] != '*') return false;
    const int hi = hexDigit(buf_[len_ - 2]);
    const int lo = hexDigit(buf_[len_ - 1]);
    const size_t end = len_ - 3;
    if (hi < 0 || lo < 0 || crc8(buf_, end) != hi * 16 + lo) return false;

    // Exactly 7 whole numbers separated by commas.
    int v[7];
    size_t i = 0;
    for (int f = 0; f < 7; f++) {
      if (f > 0 && (i >= end || buf_[i++] != ',')) return false;
      const bool negative = i < end && buf_[i] == '-';
      if (negative) i++;
      int value = 0;
      int digits = 0;
      while (i < end && buf_[i] >= '0' && buf_[i] <= '9') {
        if (++digits > 4) return false;
        value = value * 10 + (buf_[i++] - '0');
      }
      if (digits == 0) return false;
      v[f] = negative ? -value : value;
    }
    if (i != end) return false;

    if (v[0] != 1 || v[1] < 0 || v[1] > 1 || v[2] < 0 || v[2] > 1 ||
        v[3] < 800 || v[3] > 2200 || v[4] < 800 || v[4] > 2200 ||
        v[5] < 0 || v[5] > 100 || v[6] < -140 || v[6] > 0) {
      return false;
    }

    out.demo = v[1] == 1;
    out.linkOk = v[2] == 1;
    out.steeringUs = v[3];
    out.throttleUs = v[4];
    out.linkQuality = v[5];
    out.rssiDbm = v[6];
    out.updatedMs = nowMs;
    out.received = true;
    return true;
  }
};
