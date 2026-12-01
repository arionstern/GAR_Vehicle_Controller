// PC tests. Run from this folder:
//   g++ -std=c++11 -Wall -Wextra -Werror test_telemetry.cpp -o test.exe && ./test.exe
#include "../telemetry.h"

#include <string.h>

static int failures = 0;
#define CHECK(c) \
  do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

int main() {
  char json[160]; // same size as in the ESP32 program
  Telemetry t;

  CHECK(telemetryState(t, 0) == State::NoData); // nothing received yet

  t.received = true;
  t.updatedMs = 1000;
  t.linkOk = true;
  CHECK(telemetryState(t, 1499) == State::Ok);
  CHECK(telemetryState(t, 1500) == State::NoData);
  t.linkOk = false;
  CHECK(telemetryState(t, 1499) == State::SignalLost);
  CHECK(telemetryState(t, 1500) == State::NoData); // old status is not trusted

  // Still correct when the millisecond counter wraps.
  t.linkOk = true;
  t.updatedMs = 0xFFFFFFF0u;
  CHECK(telemetryState(t, 0x10u) == State::Ok);
  CHECK(telemetryState(t, 0x300u) == State::NoData);

  // Car data appears only when the remote is connected.
  t.updatedMs = 1000;
  t.steeringUs = 1777;
  t.demo = true;
  telemetryJson(json, sizeof json, t, 1001);
  CHECK(strstr(json, "\"state\":\"REMOTE CONNECTED\"") && strstr(json, "1777") && strstr(json, "\"demo\":true"));
  t.demo = false;
  telemetryJson(json, sizeof json, t, 2000);
  CHECK(strstr(json, "NO DATA") && !strstr(json, "1777") && strstr(json, "\"demo\":false"));
  t.linkOk = false;
  telemetryJson(json, sizeof json, t, 1001);
  CHECK(strstr(json, "SIGNAL LOST") && !strstr(json, "1777"));

  // Two full demo cycles: values stay in range, every state appears, JSON fits.
  Telemetry d;
  int seen[3] = {0, 0, 0};
  for (uint32_t ms = 0; ms < 28000; ms += 10) {
    updateDemo(d, ms);
    seen[static_cast<int>(telemetryState(d, ms))]++;
    CHECK(d.steeringUs >= 1100 && d.steeringUs <= 1900);
    CHECK(d.throttleUs >= 1350 && d.throttleUs <= 1650);
    CHECK(d.linkQuality >= 90 && d.linkQuality <= 100);
    CHECK(d.rssiDbm >= -65 && d.rssiDbm <= -45);
    const int n = telemetryJson(json, sizeof json, d, ms);
    CHECK(n > 0 && n < static_cast<int>(sizeof json));
  }
  CHECK(seen[0] > 0 && seen[1] > 0 && seen[2] > 0);

  if (!failures) printf("All telemetry tests passed\n");
  return failures != 0;
}
