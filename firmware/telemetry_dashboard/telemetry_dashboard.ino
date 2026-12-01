// GAR telemetry dashboard for the ESP32.
//
// Creates its own Wi-Fi network and shows a web page at http://192.168.4.1
// Reads telemetry messages from the STM32 on GPIO16.
// It only displays data. It never sends anything to the STM32.

#include <WebServer.h>
#include <WiFi.h>

#include "page.h"
#include "telemetry.h"
#include "telemetry_link.h"

#if __has_include("config.h")
#include "config.h"
#else
#error "Copy config.example.h to config.h and choose a Wi-Fi password"
#endif

static_assert(sizeof(AP_PASSWORD) >= 9 && sizeof(AP_PASSWORD) <= 64,
              "AP_PASSWORD must be 8 to 63 characters");

// Set to true to run without the STM32, using made-up data.
constexpr bool STANDALONE_DEMO = false;
constexpr int STM32_RX_PIN = 16;
constexpr uint32_t STM32_BAUD = 115200;
constexpr uint32_t MAX_READ_GAP_MS = 200;
constexpr int WIFI_CHANNEL = 1;
constexpr int MAX_CLIENTS = 4;

WebServer server(80);
Telemetry telemetry;
TelemetryDecoder decoder;
uint32_t lastReadMs = 0;

void readStm32() {
  // If the web server was busy, waiting bytes may be old. Throw them away so
  // they are not shown as new.
  if (millis() - lastReadMs > MAX_READ_GAP_MS) {
    while (Serial2.available()) Serial2.read();
    decoder.reset();
  }
  lastReadMs = millis();
  for (int n = Serial2.available(); n > 0; n--) {
    decoder.push(static_cast<char>(Serial2.read()), millis(), telemetry);
  }
}

void handlePage() {
  server.send_P(200, "text/html", PAGE);
}

void handleData() {
  char json[160];
  telemetryJson(json, sizeof json, telemetry, millis());
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  Serial.println(STANDALONE_DEMO ? "\nGAR telemetry dashboard (ESP32 demo data)"
                                 : "\nGAR telemetry dashboard (STM32 on GPIO16)");
  pinMode(STM32_RX_PIN, INPUT_PULLUP);  // stay quiet if the wire is unplugged
  Serial2.begin(STM32_BAUD, SERIAL_8N1, STM32_RX_PIN, -1);  // receive only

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
  if (STANDALONE_DEMO) {
    updateDemo(telemetry, millis());
  } else {
    readStm32();
  }
  server.handleClient();
  delay(2);
}
