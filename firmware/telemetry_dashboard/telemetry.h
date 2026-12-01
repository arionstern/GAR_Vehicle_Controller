// Telemetry data and rules. No ESP32 code, so it can also be tested on a PC.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

constexpr uint32_t DATA_TIMEOUT_MS = 500;

struct Telemetry {
  bool received = false;  // at least one update has arrived
  bool demo = false;      // made-up data, not from the real remote
  uint32_t updatedMs = 0; // when the last update arrived
  bool linkOk = false;    // does the STM32 have a good remote signal?
  int steeringUs = 1500;
  int throttleUs = 1500;
  int linkQuality = 0;    // percent
  int rssiDbm = 0;
};

enum class State { Ok, SignalLost, NoData };

// NO DATA comes first: if updates stop, the last known signal status is old too.
inline State telemetryState(const Telemetry &t, uint32_t nowMs) {
  if (!t.received || nowMs - t.updatedMs >= DATA_TIMEOUT_MS) return State::NoData;
  return t.linkOk ? State::Ok : State::SignalLost;
}

inline const char *stateName(State s) {
  switch (s) {
    case State::Ok: return "REMOTE CONNECTED";
    case State::SignalLost: return "SIGNAL LOST";
    default: return "NO DATA";
  }
}

// Values are null unless the remote is connected, so the page cannot show old ones.
inline int telemetryJson(char *out, size_t size, const Telemetry &t, uint32_t nowMs) {
  const State s = telemetryState(t, nowMs);
  const char *d = t.demo ? "true" : "false";
  if (s != State::Ok) {
    return snprintf(out, size,
                    "{\"demo\":%s,\"state\":\"%s\",\"steering\":null,\"throttle\":null,"
                    "\"lq\":null,\"rssi\":null}",
                    d, stateName(s));
  }
  return snprintf(out, size,
                  "{\"demo\":%s,\"state\":\"%s\",\"steering\":%d,\"throttle\":%d,"
                  "\"lq\":%d,\"rssi\":%d}",
                  d, stateName(s), t.steeringUs, t.throttleUs, t.linkQuality, t.rssiDbm);
}

// Smoothly moves between -range and +range.
inline int triangle(uint32_t ms, uint32_t period, int range) {
  const int32_t p = static_cast<int32_t>(ms % period);
  const int32_t half = static_cast<int32_t>(period / 2);
  const int32_t up = p < half ? p : static_cast<int32_t>(period) - p;
  return static_cast<int>(up * 2 * range / half) - range;
}

// Made-up data, repeating every 14 s: 8 s OK, 3 s signal lost, 3 s no updates.
inline void updateDemo(Telemetry &t, uint32_t nowMs) {
  const uint32_t phase = nowMs % 14000;
  if (phase >= 11000) return;
  t.received = true;
  t.demo = true;
  t.updatedMs = nowMs;
  t.linkOk = phase < 8000;
  t.steeringUs = 1500 + triangle(nowMs, 4000, 400);
  t.throttleUs = 1500 + triangle(nowMs, 6000, 150);
  t.linkQuality = 95 + triangle(nowMs, 3000, 5);
  t.rssiDbm = -55 + triangle(nowMs, 5000, 10);
}
