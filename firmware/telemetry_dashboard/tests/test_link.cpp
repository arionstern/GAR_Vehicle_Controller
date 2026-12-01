// Tests the STM32's real message builder with the ESP32's real decoder.
// Run "make test" in firmware/telemetry_sender_demo.
#include "../telemetry_link.h"
#include "../../telemetry_sender_demo/src/telemetry_msg.h"

#include <string.h>

static int failures = 0;
#define CHECK(c) \
  do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static int feed(TelemetryDecoder &d, const char *s, size_t n, uint32_t now, Telemetry &t) {
  int good = 0;
  for (size_t i = 0; i < n; i++) good += d.push(s[i], now, t);
  return good;
}

static bool accepts(const telemetry_msg_t &m) {
  char s[TELEMETRY_MSG_SIZE];
  TelemetryDecoder d;
  Telemetry t;
  const size_t n = telemetry_msg_build(s, &m);
  return feed(d, s, n, 1, t) == 1 && t.received;
}

int main() {
  char s[TELEMETRY_MSG_SIZE];
  const telemetry_msg_t m = {true, true, 1777, 1420, 97, -52};
  const size_t n = telemetry_msg_build(s, &m);
  CHECK(n == strlen(s));
  CHECK(strncmp(s, "$1,1,1,1777,1420,97,-52*", 24) == 0 && s[n - 1] == '\n');

  // Every value survives the trip.
  TelemetryDecoder d;
  Telemetry t;
  CHECK(feed(d, s, n, 1234, t) == 1 && d.rejected == 0);
  CHECK(t.received && t.demo && t.linkOk && t.updatedMs == 1234);
  CHECK(t.steeringUs == 1777 && t.throttleUs == 1420 && t.linkQuality == 97 && t.rssiDbm == -52);
  CHECK(telemetryState(t, 1300) == State::Ok);

  // Signal lost, and real data instead of demo data.
  const telemetry_msg_t lost = {false, false, 1500, 1500, 0, -120};
  const size_t k = telemetry_msg_build(s, &lost);
  CHECK(feed(d, s, k, 2000, t) == 1 && !t.demo);
  CHECK(telemetryState(t, 2000) == State::SignalLost);
  CHECK(telemetryState(t, 2500) == State::NoData);

  // Any single flipped bit, or a message cut short, changes nothing.
  telemetry_msg_build(s, &m);
  for (size_t bit = 0; bit < n * 8; bit++) {
    char bad[TELEMETRY_MSG_SIZE];
    memcpy(bad, s, sizeof bad);
    bad[bit / 8] = static_cast<char>(bad[bit / 8] ^ (1 << (bit % 8)));
    TelemetryDecoder x;
    Telemetry y;
    CHECK(feed(x, bad, n, 1, y) == 0 && !y.received && y.steeringUs == 1500);
  }
  for (size_t cut = 0; cut < n; cut++) {
    TelemetryDecoder x;
    Telemetry y;
    CHECK(feed(x, s, cut, 1, y) == 0 && !y.received);
    CHECK(feed(x, s, n, 2, y) == 1 && y.steeringUs == 1777);  // next one still works
  }

  // Out-of-range values are rejected, even with a correct checksum.
  const telemetry_msg_t limits1 = {true, true, 800, 2200, 0, -140};
  const telemetry_msg_t limits2 = {true, true, 2200, 800, 100, 0};
  CHECK(accepts(limits1) && accepts(limits2));
  const telemetry_msg_t bad[] = {
      {true, true, 799, 1500, 50, -50},  {true, true, 2201, 1500, 50, -50},
      {true, true, 1500, 799, 50, -50},  {true, true, 1500, 2201, 50, -50},
      {true, true, 1500, 1500, 101, -50}, {true, true, 1500, 1500, -1, -50},
      {true, true, 1500, 1500, 50, 1},   {true, true, 1500, 1500, 50, -141},
      {true, true, 99999, 1500, 50, -50},
  };
  for (const auto &b : bad) CHECK(!accepts(b));

  // Long or random noise is safe, and the next real message still works.
  TelemetryDecoder z;
  Telemetry q;
  z.push('$', 1, q);
  for (int i = 0; i < 1000; i++) z.push('1', 1, q);
  CHECK(!q.received && z.rejected == 1);
  uint32_t r = 1;
  for (int i = 0; i < 200000; i++) {
    r = r * 1664525u + 1013904223u;
    z.push(static_cast<char>(r >> 24), 1, q);
  }
  CHECK(feed(z, s, n, 2, q) == 1 && q.steeringUs == 1777);

  if (!failures) printf("All STM32-to-ESP32 message tests passed\n");
  return failures != 0;
}
