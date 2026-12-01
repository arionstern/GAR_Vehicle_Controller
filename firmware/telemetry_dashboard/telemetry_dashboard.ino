// GAR telemetry dashboard for the ESP32.
//
// Creates its own Wi-Fi network and shows a web page at http://192.168.4.1
// This version uses made-up data. It only displays data. It cannot control the car.

#include <WebServer.h>
#include <WiFi.h>

#include "page.h"
#include "telemetry.h"

#if __has_include("config.h")
#include "config.h"
#else
#error "Copy config.example.h to config.h and choose a Wi-Fi password"
#endif

static_assert(sizeof(AP_PASSWORD) >= 9 && sizeof(AP_PASSWORD) <= 64,
              "AP_PASSWORD must be 8 to 63 characters");

constexpr bool DEMO_MODE = true;
constexpr int WIFI_CHANNEL = 1;
constexpr int MAX_CLIENTS = 4;

WebServer server(80);
Telemetry telemetry;

void handlePage() {
  server.send_P(200, "text/html", PAGE);
}

void handleData() {
  char json[160];
  telemetryJson(json, sizeof json, telemetry, millis(), DEMO_MODE);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nGAR telemetry dashboard (DEMO DATA)");

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(AP_NAME, AP_PASSWORD, WIFI_CHANNEL, false, MAX_CLIENTS)) {
    Serial.println("Wi-Fi failed to start. Restarting in 5 seconds.");
    delay(5000);
    ESP.restart();
  }
  // The car's radio also uses 2.4 GHz, so keep this Wi-Fi signal low.
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  server.on("/", HTTP_GET, handlePage);
  server.on("/data", HTTP_GET, handleData);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();

  Serial.print("Wi-Fi network: ");
  Serial.println(AP_NAME);
  Serial.print("Open: http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  if (DEMO_MODE) {
    updateDemo(telemetry, millis());
  }
  server.handleClient();
  delay(2);
}
